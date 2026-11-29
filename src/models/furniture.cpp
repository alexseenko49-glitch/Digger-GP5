// Furniture from the "Мебель" shop (port of the original FUR table) + workbench.
#include "models/models.h"

namespace models {
using gfx::Mat;

bool furniture(MeshBuilder& mb, const std::string& n) {
    // b(w,h,d,c,x,y,z): box with bottom at y (as in the original mkF)
    auto b = [&](float w, float h, float d, unsigned c, float x, float y, float z, unsigned char a = 255) {
        mb.box({x, y + h / 2, z}, {w, h, d}, hex(c, a));
    };
    if (n == "Диван") {
        mb.mat(Mat::Fabric);
        b(2.1f, .45f, .9f, 0x6a3a5a, 0, 0, 0); b(2.1f, .55f, .22f, 0x5a2f4c, 0, .45f, -.34f); b(.2f, .3f, .9f, 0x5a2f4c, -1, .45f, 0); b(.2f, .3f, .9f, 0x5a2f4c, 1, .45f, 0);
    } else if (n == "Кресло") {
        mb.mat(Mat::Fabric);
        b(.9f, .4f, .85f, 0x3a5a7a, 0, 0, 0); b(.9f, .6f, .2f, 0x2f4c66, 0, .4f, -.32f); b(.14f, .28f, .85f, 0x2f4c66, -.4f, .4f, 0); b(.14f, .28f, .85f, 0x2f4c66, .4f, .4f, 0);
    } else if (n == "Стол") {
        mb.mat(Mat::Wood);
        b(1.4f, .08f, .8f, 0xb08a5a, 0, .72f, 0);
        for (float x : {-.6f, .6f}) for (float z : {-.32f, .32f}) b(.07f, .72f, .07f, 0x8a6a48, x, 0, z);
    } else if (n == "Шкаф") {
        mb.mat(Mat::Wood);
        b(1.2f, 2.1f, .55f, 0x9a7a5a, 0, 0, 0); b(.02f, 1.9f, .02f, 0x2a1a0a, 0, .1f, .28f);
        mb.mat(Mat::PaintedMetal);
        b(.05f, .18f, .04f, 0xd8c070, -.08f, 1, .29f); b(.05f, .18f, .04f, 0xd8c070, .08f, 1, .29f);
    } else if (n == "Кровать") {
        mb.mat(Mat::Wood);
        b(1.5f, .35f, 2.1f, 0x8a6a48, 0, 0, 0); b(1.5f, .9f, .1f, 0x6a4a34, 0, 0, -1.05f);
        mb.mat(Mat::Fabric);
        b(1.4f, .2f, 1.9f, 0xe8e0d0, 0, .35f, .05f); b(1.4f, .1f, 1, 0x3a5a8a, 0, .55f, .45f); b(.6f, .12f, .35f, 0xffffff, 0, .55f, -.8f);
    } else if (n == "Аквариум") {
        mb.mat(Mat::Wood);
        b(1.2f, .7f, .5f, 0x5a4a3a, 0, 0, 0);
        mb.mat(Mat::Glass);
        b(1.1f, .5f, .45f, 0x66c8ff, 0, .7f, 0, 115);
        mb.mat(Mat::Plain);
        b(.12f, .07f, .04f, 0xff8a2a, .2f, .85f, 0);
    } else if (n == "Пианино") {
        mb.mat(Mat::Wood);
        b(1.5f, 1.1f, .6f, 0x1a1a1e, 0, 0, 0); b(1.5f, .06f, .7f, 0x111114, 0, 1.1f, .02f);
        mb.mat(Mat::Plain);
        b(1.4f, .05f, .4f, 0xf4f4ee, 0, .7f, .35f);
    } else if (n == "Лампа") {
        mb.mat(Mat::PaintedMetal);
        b(.3f, .04f, .3f, 0x333333, 0, 0, 0); b(.04f, 1.4f, .04f, 0x333333, 0, 0, 0);
        mb.mat(Mat::Emissive);
        b(.4f, .3f, .4f, 0xffe2a8, 0, 1.35f, 0);
    } else if (n == "Ковёр") {
        mb.mat(Mat::Fabric);
        b(2.4f, .03f, 1.6f, 0x8a2a2a, 0, 0, 0); b(2, .035f, 1.2f, 0xc8a030, 0, 0, 0);
    } else if (n == "Холодильник") {
        mb.mat(Mat::PaintedMetal);
        b(.8f, 1.9f, .7f, 0xe8e8e8, 0, 0, 0); b(.76f, .02f, .02f, 0x888888, 0, 1.1f, .36f);
        b(.04f, .5f, .04f, 0x888888, .3f, 1.25f, .37f); b(.04f, .7f, .04f, 0x888888, .3f, .2f, .37f);
    } else if (n == "Стул") {
        mb.mat(Mat::Wood);
        b(.5f, .06f, .5f, 0xa07a50, 0, .45f, 0); b(.5f, .5f, .06f, 0x8a6a48, 0, .5f, -.22f);
        for (float x : {-.2f, .2f}) for (float z : {-.2f, .2f}) b(.05f, .45f, .05f, 0x7a5a3e, x, 0, z);
    } else if (n == "Картина") {
        mb.mat(Mat::Wood);
        b(1.2f, 1.15f, .08f, 0x6a4a2e, 0, 0, 0);
        mb.mat(Mat::Plain);
        b(1.05f, .95f, .02f, 0xdddddd, 0, .1f, .05f);
    } else if (n == "Золотой унитаз") {
        mb.mat(Mat::PaintedMetal);
        b(.45f, .4f, .55f, 0xffc820, 0, 0, 0); b(.4f, .5f, .2f, 0xffc820, 0, .4f, -.3f); b(.5f, .05f, .55f, 0xfff0a0, 0, .4f, .03f);
    } else if (n == "Верстак") {
        mb.mat(Mat::Wood);
        b(1.6f, .1f, .8f, 0xa07a50, 0, .85f, 0);
        for (float x : {-.72f, .72f}) for (float z : {-.32f, .32f}) b(.08f, .85f, .08f, 0x6a5a4a, x, 0, z);
        b(1.5f, .06f, .7f, 0x8a7a52, 0, .3f, 0); b(1.5f, .7f, .05f, 0x8a7a52, 0, 1.05f, -.4f);
        mb.mat(Mat::RustMetal);
        b(.16f, .16f, .2f, 0x555a60, -.6f, .95f, .28f); b(.3f, .12f, .25f, 0x6a6e72, .3f, .95f, 0);
        mb.mat(Mat::Plain);
        const unsigned tc[3] = {0x999999, 0xaa3322, 0x3a5a8a};
        for (int k = 0; k < 5; k++) b(.05f, .4f, .03f, tc[k % 3], -.5f + k * .25f, 1.2f, -.37f);
    } else {
        return false;
    }
    return true;
}

}  // namespace models
