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
#include <rtl/ustring.hxx>
#include <cairo.h>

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
        for (SalFrame* pSalFrame : getFrames())
        {
            auto* pFrame = static_cast<SvpSalFrame*>(pSalFrame);
            cairo_surface_t* pSurf = pFrame->getSurface();
            if (!pSurf)
                continue;
            const int w = cairo_image_surface_get_width(pSurf);
            const int h = cairo_image_surface_get_height(pSurf);
            const int stride = cairo_image_surface_get_stride(pSurf);
            const auto* px = cairo_image_surface_get_data(pSurf);
            if (px && w > 0 && h > 0 && stride >= w * 4)
            {
                m_surface.markFullDirty();
                m_surface.presentArgb32(
                    px,
                    static_cast<uint32_t>(w),
                    static_cast<uint32_t>(h),
                    static_cast<uint32_t>(stride));
            }
            break;
        }
    }

    void pumpPurpleOSEvents()
    {
        SvpSalFrame* pTarget = nullptr;
        for (SalFrame* pSalFrame : getFrames())
        {
            pTarget = static_cast<SvpSalFrame*>(pSalFrame);
            break;
        }
        if (!pTarget)
            return;

        uint32_t rw = 0, rh = 0;
        if (m_surface.pollResize(rw, rh))
        {
            pTarget->SetPosSize(0, 0, static_cast<tools::Long>(rw), static_cast<tools::Long>(rh),
                SAL_FRAME_POSSIZE_WIDTH | SAL_FRAME_POSSIZE_HEIGHT);
        }

        PurpleOSEvent ev{};
        while (purpleos_window_poll(&ev) > 0)
        {
            const uint64_t now = purpleos_ticks_ms();
            switch (ev.kind)
            {
                case PURPLE_EV_KEY_DOWN:
                case PURPLE_EV_KEY_UP:
                {
                    const purpleos::TranslatedKey tk = purpleos::translateKey(ev.code, ev.modifiers);
                    SalKeyEvent aKey{};
                    aKey.mnCode = tk.vclKeyCode;
                    aKey.mnCharCode = tk.charCode;
                    aKey.mnRepeat = 0;
                    PostEvent(
                        pTarget,
                        new SalKeyEvent(aKey),
                        ev.kind == PURPLE_EV_KEY_DOWN ? SalEvent::KeyInput : SalEvent::KeyUp);
                    break;
                }
                case PURPLE_EV_MOUSE_MOV:
                case PURPLE_EV_MOUSE_DN:
                case PURPLE_EV_MOUSE_UP:
                {
                    SalMouseEvent aMouse{};
                    aMouse.mnTime = now;
                    aMouse.mnX = ev.x;
                    aMouse.mnY = ev.y;
                    aMouse.mnButton = purpleos::translateMouseButton(ev.code);
                    aMouse.mnCode = purpleos::translateModifiers(ev.modifiers);
                    const SalEvent eType =
                        ev.kind == PURPLE_EV_MOUSE_MOV ? SalEvent::MouseMove :
                        ev.kind == PURPLE_EV_MOUSE_DN  ? SalEvent::MouseButtonDown :
                                                         SalEvent::MouseButtonUp;
                    PostEvent(pTarget, new SalMouseEvent(aMouse), eType);
                    break;
                }
                case PURPLE_EV_SCROLL:
                {
                    const purpleos::TranslatedWheel tw = purpleos::translateWheel(
                        ev.x, ev.y, ev.modifiers);
                    SalWheelMouseEvent aWheel{};
                    aWheel.mnTime = now;
                    aWheel.mnX = ev.x;
                    aWheel.mnY = ev.y;
                    aWheel.mnDelta = tw.horizontal ? tw.deltaX : tw.deltaY;
                    aWheel.mnNotchDelta = aWheel.mnDelta > 0 ? 1 : -1;
                    aWheel.mnScrollLines = 3;
                    aWheel.mbHorz = tw.horizontal;
                    aWheel.mnCode = tw.modifiers;
                    PostEvent(pTarget, new SalWheelMouseEvent(aWheel), SalEvent::WheelMouse);
                    break;
                }
                case PURPLE_EV_RESIZE:
                    pTarget->SetPosSize(0, 0, ev.x, ev.y,
                        SAL_FRAME_POSSIZE_WIDTH | SAL_FRAME_POSSIZE_HEIGHT);
                    m_surface.markFullDirty();
                    break;
                case PURPLE_EV_CLOSE:
                    PostEvent(pTarget, nullptr, SalEvent::Close);
                    break;
                case PURPLE_EV_FOCUS_IN:
                    PostEvent(pTarget, nullptr, SalEvent::GetFocus);
                    break;
                case PURPLE_EV_FOCUS_OUT:
                    PostEvent(pTarget, nullptr, SalEvent::LoseFocus);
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
        const bool bWasEvent = SvpSalInstance::DoYield(bWait, bHandleAllCurrentEvents);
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
