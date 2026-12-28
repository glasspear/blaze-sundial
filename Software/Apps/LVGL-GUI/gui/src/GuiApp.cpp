#include <new>

#include "gui/model/Model.hpp"
#include "gui/screens/FaceScreen.hpp"
#include "una_kit/Assets.hpp"

#include "SDK/GUI/LVGL/Draw.hpp"

namespace
{
alignas(Model) uint8_t sModelStorage[sizeof(Model)];
alignas(FaceScreen) uint8_t sFaceStorage[sizeof(FaceScreen)];
Model*      sModel = nullptr;
FaceScreen* sFace  = nullptr;
} // namespace

extern "C" const lv_font_t* una_lvgl_default_font(void)
{
    return UnaKit::defaultFont();
}

extern "C" void una_lvgl_app_init(void)
{
    SDK::LVGL::Draw::init();
    sModel = new (sModelStorage) Model();
    sFace  = new (sFaceStorage) FaceScreen(*sModel);
    sFace->create();
    lv_screen_load(sFace->root());
}
