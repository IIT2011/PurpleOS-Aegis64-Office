/*
 * Purple OS / Aegis64 VCL SalInstance backend for full LibreOffice.
 *
 * Subclasses SvpSalInstance & SvpSalSystem (from vcl/headless/) so all of
 * LibreOffice's menus, toolbars, dialogs, Writer, Calc, Impress, Draw, Math,
 * Base, and theme icons render via Cairo into an ARGB32 surface that is
 * presented through purpleos::CompositorSurface, while live official menu
 * bars sync dynamically into Purple OS's top bar via purpleos::AppBarBridge.
 */
#include <headless/svpinst.hxx>
#include <headless/svpframe.hxx>
#include <headless/svpdummies.hxx>
#include <unx/gendata.hxx>
#include <vcl/event.hxx>
#include <vcl/keycodes.hxx>
#include <vcl/svapp.hxx>
#include <rtl/ustring.hxx>
#include <cairo.h>
#include <cstdlib>
#include <time.h>
#include <unistd.h>

#include "purpleos_appbar.hxx"
#include "purpleos_bridge.h"
#include "purpleos_compositor.hxx"
#include "purpleos_input.hxx"
#include "purpleos_menu.hxx"

namespace {

class PurpleOSSalSystem final : public SvpSalSystem
{
public:
    PurpleOSSalSystem() = default;

    unsigned int GetDisplayScreenCount() override { return 1; }

    AbsoluteScreenPixelRectangle GetDisplayScreenPosSizePixel(unsigned int nScreen) override
    {
        if (nScreen != 0)
            return AbsoluteScreenPixelRectangle();
        uint32_t w = 1280, h = 800;
        if (purpleos_window_size(&w, &h) < 0 || w == 0 || h == 0)
        {
            w = 1280;
            h = 800;
        }
        return AbsoluteScreenPixelRectangle(
            AbsoluteScreenPixelPoint(0, 0),
            AbsoluteScreenPixelSize(static_cast<tools::Long>(w), static_cast<tools::Long>(h)));
    }

    void ShowNativeMessageBox(const OUString& rTitle, const OUString& rMessage) override
    {
        OString t = rTitle.toUtf8();
        OString m = rMessage.toUtf8();
        purpleos_notify(t.getStr(), m.getStr(), 1);
    }
};

class PurpleOSSalInstance final : public SvpSalInstance
{
    purpleos::CompositorSurface m_surface;
    purpleos::AppBarBridge m_appBar;
    purpleos::MenuBarMirror m_menuMirror;

    void presentActiveFrame()
    {
        cairo_surface_t* bestSurf = nullptr;
        int bestW = 0, bestH = 0, bestStride = 0;
        const uint8_t* bestPx = nullptr;
        int64_t bestArea = 0;

        for (SalFrame* pSalFrame : getFrames())
        {
            auto* pFrame = static_cast<SvpSalFrame*>(pSalFrame);
            if (!pFrame->isVisible())
                continue;
            cairo_surface_t* pSurf = pFrame->getSurface();
            if (!pSurf)
                continue;
            const int w = cairo_image_surface_get_width(pSurf);
            const int h = cairo_image_surface_get_height(pSurf);
            if (w < 64 || h < 64)
                continue;
            cairo_surface_flush(pSurf);
            const int stride = cairo_image_surface_get_stride(pSurf);
            const auto* px = cairo_image_surface_get_data(pSurf);
            if (px && stride >= w * 4)
            {
                const int64_t area = static_cast<int64_t>(w) * static_cast<int64_t>(h);
                if (area > bestArea)
                {
                    bestArea = area;
                    bestSurf = pSurf;
                    bestW = w;
                    bestH = h;
                    bestStride = stride;
                    bestPx = px;
                }
            }
        }

        if (bestSurf && bestPx)
        {
            const auto* p32 = reinterpret_cast<const uint32_t*>(bestPx);
            const size_t stride32 = static_cast<size_t>(bestStride / 4);
            uint64_t hash = (static_cast<uint64_t>(bestW) << 32) ^ static_cast<uint64_t>(bestH);
            const int stepY = std::max(1, bestH / 16);
            const int stepX = std::max(1, bestW / 16);
            for (int y = 0; y < bestH; y += stepY)
            {
                for (int x = 0; x < bestW; x += stepX)
                {
                    hash = hash * 1315423911ULL ^ p32[static_cast<size_t>(y) * stride32 + x];
                }
            }
            static uint64_t last_hash = 0;
            static bool has_presented = false;
            if (has_presented && hash == last_hash)
                return;
            has_presented = true;
            last_hash = hash;

            m_surface.markFullDirty();
            m_surface.presentArgb32(
                bestPx,
                static_cast<uint32_t>(bestW),
                static_cast<uint32_t>(bestH),
                static_cast<uint32_t>(bestStride));
        }
    }

    void pumpPurpleOSEvents()
    {
        SvpSalFrame* pTarget = nullptr;
        int64_t bestArea = 0;
        for (SalFrame* pSalFrame : getFrames())
        {
            auto* pFrame = static_cast<SvpSalFrame*>(pSalFrame);
            if (!pFrame->isVisible())
                continue;
            cairo_surface_t* pSurf = pFrame->getSurface();
            if (!pSurf)
                continue;
            const int w = cairo_image_surface_get_width(pSurf);
            const int h = cairo_image_surface_get_height(pSurf);
            const int64_t area = static_cast<int64_t>(w) * static_cast<int64_t>(h);
            if (area > bestArea)
            {
                bestArea = area;
                pTarget = pFrame;
            }
        }
        if (!pTarget)
            return;

        uint32_t rw = 0, rh = 0;
        if (m_surface.pollResize(rw, rh))
        {
            pTarget->SetPosSize(0, 0, static_cast<tools::Long>(rw), static_cast<tools::Long>(rh),
                SAL_FRAME_POSSIZE_WIDTH | SAL_FRAME_POSSIZE_HEIGHT);
        }

        static uint32_t s_lastButtons = 0;
        static int32_t s_lastX = -1;
        static int32_t s_lastY = -1;

        PurpleOSEvent ev{};
        while (purpleos_window_poll(&ev) > 0)
        {
            const uint64_t now = purpleos_ticks_ms();
            switch (ev.kind)
            {
                case PURPLE_EV_KEY:
                {
                    const purpleos::TranslatedKey tk = purpleos::translateKey(ev.arg1, ev.arg2);
                    if (tk.vclKeyCode != 0 || tk.charCode != 0)
                    {
                        SalKeyEvent aKey{};
                        aKey.mnCode = tk.vclKeyCode;
                        aKey.mnCharCode = tk.charCode;
                        aKey.mnRepeat = 0;
                        pTarget->CallCallback(SalEvent::KeyInput, &aKey);
                        pTarget->CallCallback(SalEvent::KeyUp, &aKey);
                    }
                    break;
                }
                case PURPLE_EV_POINTER:
                {
                    const int32_t cx = static_cast<int32_t>(ev.arg1);
                    const int32_t cy = static_cast<int32_t>(ev.arg2);
                    const uint32_t buttons = ev.arg3 & 0xFFu;
                    const int8_t scroll = static_cast<int8_t>((ev.arg3 >> 8) & 0xFFu);

                    if (cx != s_lastX || cy != s_lastY)
                    {
                        s_lastX = cx;
                        s_lastY = cy;
                        SalMouseEvent aMove{};
                        aMove.mnTime = now;
                        aMove.mnX = cx;
                        aMove.mnY = cy;
                        aMove.mnButton = 0;
                        aMove.mnCode = purpleos::translateMouseButton(buttons);
                        pTarget->CallCallback(SalEvent::MouseMove, &aMove);
                    }

                    const uint32_t changed = buttons ^ s_lastButtons;
                    for (uint32_t bit : {1u, 2u, 4u})
                    {
                        if (changed & bit)
                        {
                            SalMouseEvent aBtn{};
                            aBtn.mnTime = now;
                            aBtn.mnX = cx;
                            aBtn.mnY = cy;
                            aBtn.mnButton = purpleos::translateMouseButton(bit);
                            aBtn.mnCode = 0;
                            pTarget->CallCallback(
                                (buttons & bit) ? SalEvent::MouseButtonDown : SalEvent::MouseButtonUp,
                                &aBtn);
                        }
                    }
                    s_lastButtons = buttons;

                    if (scroll != 0)
                    {
                        const purpleos::TranslatedWheel tw = purpleos::translateWheel(0, scroll, 0);
                        SalWheelMouseEvent aWheel{};
                        aWheel.mnTime = now;
                        aWheel.mnX = cx;
                        aWheel.mnY = cy;
                        aWheel.mnDelta = tw.deltaY;
                        aWheel.mnNotchDelta = aWheel.mnDelta > 0 ? 1 : -1;
                        aWheel.mnScrollLines = 3;
                        aWheel.mbHorz = false;
                        aWheel.mnCode = 0;
                        pTarget->CallCallback(SalEvent::WheelMouse, &aWheel);
                    }
                    break;
                }
                case PURPLE_EV_RESIZE:
                    pTarget->SetPosSize(0, 0, ev.arg1, ev.arg2,
                        SAL_FRAME_POSSIZE_WIDTH | SAL_FRAME_POSSIZE_HEIGHT);
                    m_surface.markFullDirty();
                    break;
                case PURPLE_EV_CLOSE:
                    pTarget->CallCallback(SalEvent::Close, nullptr);
                    break;
                case PURPLE_EV_FOCUS:
                    pTarget->CallCallback(ev.arg1 ? SalEvent::GetFocus : SalEvent::LoseFocus, nullptr);
                    break;
                default:
                    break;
            }
        }
    }

public:
    explicit PurpleOSSalInstance(std::unique_ptr<SalYieldMutex> pMutex)
        : SvpSalInstance(std::move(pMutex), new GenericUnixSalData)
    {
        if (access("/lo/share/fonts/truetype/fc_local.conf", R_OK) == 0)
        {
            setenv("FONTCONFIG_FILE", "/lo/share/fonts/truetype/fc_local.conf", 0);
            setenv("FONTCONFIG_PATH", "/lo/share/fonts/truetype", 0);
        }
    }

    ~PurpleOSSalInstance() override
    {
        m_surface.destroy();
    }

    purpleos::AppBarBridge& appBar() { return m_appBar; }

    std::unique_ptr<SalSystem> CreateSalSystem() override
    {
        return std::make_unique<PurpleOSSalSystem>();
    }

    bool DoYield(bool bWait, bool bHandleAllCurrentEvents) override
    {
        pumpPurpleOSEvents();
        bool bWasEvent = SvpSalInstance::DoYield(false, bHandleAllCurrentEvents);
        if (!bWasEvent && bWait && IsMainThread())
        {
            {
                SolarMutexReleaser aReleaser;
                struct timespec ts { 0, 15000000 };
                nanosleep(&ts, nullptr);
            }
            pumpPurpleOSEvents();
            bWasEvent = SvpSalInstance::DoYield(false, bHandleAllCurrentEvents);
        }
        else if (!bWasEvent && bWait)
        {
            bWasEvent = SvpSalInstance::DoYield(true, bHandleAllCurrentEvents);
        }
        m_appBar.syncIfDirty();
        presentActiveFrame();
        return bWasEvent;
    }
};

} // namespace

extern "C" SalInstance* create_SalInstance()
{
    return new PurpleOSSalInstance(std::make_unique<SvpSalYieldMutex>());
}
