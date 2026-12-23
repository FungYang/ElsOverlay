#ifndef BUFFVISIONCONFIG_H
#define BUFFVISIONCONFIG_H

#include <QSize>

namespace BuffVisionConfig
{

constexpr int FULL_HD_WIDTH  = 1920;
constexpr int FULL_HD_HEIGHT = 1080;

constexpr int FULL_HD_CROP_WIDTH  = 28;
constexpr int FULL_HD_CROP_HEIGHT = 20;


constexpr int TWO_K_WIDTH  = 2560;
constexpr int TWO_K_HEIGHT = 1440;

constexpr int TWO_K_CROP_WIDTH  = 32;
constexpr int TWO_K_CROP_HEIGHT = 18;


// Vale per tutti i monitor alti 1440 pixel e larghi almeno 2560
// (2560x1440, ultrawide 3440x1440, ...).
inline bool is2K(
    const QSize &screenSize
    )
{
    return
        screenSize.height() == TWO_K_HEIGHT &&
        screenSize.width() >= TWO_K_WIDTH;
}


inline QSize cropSizeForScreen(
    const QSize &screenSize
    )
{
    if(is2K(screenSize))
    {
        return QSize(
            TWO_K_CROP_WIDTH,
            TWO_K_CROP_HEIGHT
            );
    }

    // Full HD e fallback

    return QSize(
        FULL_HD_CROP_WIDTH,
        FULL_HD_CROP_HEIGHT
        );
}

}

#endif