#include <SDL.h>

#include <charconv>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "SDK/Kernel/KernelProviderGUI.hpp"
#include "SDK/Kernel/KernelProviderService.hpp"
#include "SDK/Port/LVGL/LvglPort.hpp"
#include "SDK/Simulator/App/AppMessageCore.hpp"
#include "SDK/Simulator/App/KernelMessageDispatcher.hpp"
#include "SDK/Simulator/Kernel/Kernel.hpp"
#include "SDK/Simulator/Kernel/Mock/Backlight.hpp"
#include "SDK/Simulator/Kernel/Mock/Buzzer.hpp"
#include "SDK/Simulator/Kernel/Mock/System.hpp"
#include "SDK/Simulator/Kernel/Mock/Vibro.hpp"
#include "SDK/Simulator/LVGL/LvglHost.hpp"

#include "Service.hpp"

#define LOG_MODULE_PRX   "main"
#define LOG_MODULE_LEVEL LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

extern "C" void una_lvgl_app_init(void);

namespace
{

bool saveFrameBmp(const uint8_t* abgr2222, int width, int height, const std::string& path)
{
    if (!abgr2222 || width <= 0 || height <= 0) {
        return false;
    }

    const uint32_t rowBytes    = static_cast<uint32_t>(width) * 3u;
    const uint32_t padBytes    = (4u - (rowBytes % 4u)) % 4u;
    const uint32_t strideBytes = rowBytes + padBytes;
    const uint32_t pixelBytes  = strideBytes * static_cast<uint32_t>(height);
    const uint32_t fileSize    = 54u + pixelBytes;

    std::vector<uint8_t> bmp(fileSize, 0);
    bmp[0]  = 'B';
    bmp[1]  = 'M';
    bmp[2]  = static_cast<uint8_t>(fileSize & 0xFFu);
    bmp[3]  = static_cast<uint8_t>((fileSize >> 8) & 0xFFu);
    bmp[4]  = static_cast<uint8_t>((fileSize >> 16) & 0xFFu);
    bmp[5]  = static_cast<uint8_t>((fileSize >> 24) & 0xFFu);
    bmp[10] = 54;
    bmp[14] = 40;
    const uint32_t w = static_cast<uint32_t>(width);
    const uint32_t h = static_cast<uint32_t>(height);
    bmp[18] = static_cast<uint8_t>(w & 0xFFu);
    bmp[19] = static_cast<uint8_t>((w >> 8) & 0xFFu);
    bmp[20] = static_cast<uint8_t>((w >> 16) & 0xFFu);
    bmp[21] = static_cast<uint8_t>((w >> 24) & 0xFFu);
    bmp[22] = static_cast<uint8_t>(h & 0xFFu);
    bmp[23] = static_cast<uint8_t>((h >> 8) & 0xFFu);
    bmp[24] = static_cast<uint8_t>((h >> 16) & 0xFFu);
    bmp[25] = static_cast<uint8_t>((h >> 24) & 0xFFu);
    bmp[26] = 1;
    bmp[28] = 24;

    uint8_t* dst = bmp.data() + 54;
    for (int y = height - 1; y >= 0; --y) {
        const uint8_t* srcRow = abgr2222 + static_cast<size_t>(y) * static_cast<size_t>(width);
        uint8_t*       dstRow = dst + static_cast<size_t>(height - 1 - y) * strideBytes;
        for (int x = 0; x < width; ++x) {
            const uint8_t px  = srcRow[x];
            dstRow[x * 3 + 0] = static_cast<uint8_t>(((px >> 4) & 0x03u) * 85u);
            dstRow[x * 3 + 1] = static_cast<uint8_t>(((px >> 2) & 0x03u) * 85u);
            dstRow[x * 3 + 2] = static_cast<uint8_t>((px & 0x03u) * 85u);
        }
    }

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out.write(reinterpret_cast<const char*>(bmp.data()), static_cast<std::streamsize>(bmp.size()));
    return out.good();
}

void runCapture(const std::string& captureDir)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(1800));
    const std::string fullPath = captureDir + "/face.bmp";
    saveFrameBmp(SDK::LVGL::Port::GetInstance().frame(),
                 SDK::LVGL::kDisplayWidth,
                 SDK::LVGL::kDisplayHeight,
                 fullPath);
    SDL_Event ev {};
    ev.type = SDL_QUIT;
    SDL_PushEvent(&ev);
}

} // namespace

int main(int argc, char** argv)
{
    int         scale = 2;
    std::string captureDir;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--scale" && i + 1 < argc) {
            const std::string val    = argv[++i];
            int               parsed = 0;
            const auto        res    = std::from_chars(val.data(), val.data() + val.size(), parsed);
            if (res.ec == std::errc{} && parsed >= 1 && parsed <= 6) {
                scale = parsed;
            }
        } else if (arg == "--capture-dir" && i + 1 < argc) {
            captureDir = argv[++i];
        }
    }

    SDK::Simulator::Mock::SystemService serviceSystem;
    SDK::Simulator::Kernel              serviceKernel("service");
    SDK::Simulator::Mock::SystemGUI     guiSystem;
    SDK::Simulator::Kernel              guiKernel("gui");

    SDK::App::MessageCore  appMessageCore;
    SDK::App::DualAppComm& appComm = appMessageCore.getAppComm();

    serviceKernel.setIAppComm(appComm.getServiceComm());
    serviceKernel.setISystem(&serviceSystem);
    guiKernel.setIAppComm(appComm.getGuiComm());
    guiKernel.setISystem(&guiSystem);
    SDK::Simulator::KernelHolder::Create(guiKernel);

    Logger_init(serviceKernel.getKernel().log);
    SDK::KernelProviderService::CreateInstance(&serviceKernel.getKernel());
    SDK::KernelProviderGUI::CreateInstance(&guiKernel.getKernel());

    Service service(SDK::KernelProviderService::GetInstance().getKernel());

    SDK::Simulator::Mock::Backlight    backlight;
    SDK::Simulator::Mock::Buzzer       buzzer;
    SDK::Simulator::Mock::Vibro        vibro;
    SDK::App::KernelMessageDispatcher  dispatcher(appComm, appComm.getMsgManager(), vibro, backlight, buzzer);

    SDK::Simulator::LvglHost::Options options;
    options.title = "Blaze Sundial";
    options.scale = scale;
    SDK::Simulator::LvglHost host(appComm, serviceKernel.getKernel(), options);
    if (!host.init()) {
        return 1;
    }

    std::thread serviceThread(&Service::run, &service);
    std::thread dispatcherThread(&SDK::App::KernelMessageDispatcher::run, &dispatcher);

    SDK::LVGL::Port& port = SDK::LVGL::Port::GetInstance();
    port.init();
    una_lvgl_app_init();

    host.start();
    std::thread captureThread;
    if (!captureDir.empty()) {
        captureThread = std::thread(&runCapture, captureDir);
    }
    host.run();
    if (captureThread.joinable()) {
        captureThread.join();
    }
    host.shutdown();

    serviceThread.join();
    dispatcherThread.join();
    return 0;
}
