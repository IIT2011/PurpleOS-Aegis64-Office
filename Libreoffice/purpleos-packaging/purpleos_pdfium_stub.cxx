#include <memory>
class CFX_GEModule {
public:
    class PlatformIface {
    public:
        static std::unique_ptr<PlatformIface> Create();
    };
};
std::unique_ptr<CFX_GEModule::PlatformIface> CFX_GEModule::PlatformIface::Create() {
    return nullptr;
}
