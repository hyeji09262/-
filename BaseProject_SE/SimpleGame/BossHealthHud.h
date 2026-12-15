#pragma once

#include <algorithm>
#include <string>

#include "Renderer.h"

namespace BossHealthHud
{
inline void Draw(Renderer& renderer, int screenWidth, int screenHeight,
                 const std::string& name, float health, float maximum)
{
    if (maximum <= 0.f || health <= 0.f)
    {
        return;
    }

    const float scale = (std::min)(screenWidth / 1280.f, screenHeight / 800.f);
    const float offsetX = (screenWidth - 1280.f * scale) * .5f;
    const float offsetY = (screenHeight - 800.f * scale) * .5f;
    const auto rectangle = [&](float x, float y, float width, float height,
                               float red, float green, float blue, float alpha = 1.f)
    {
        const float left = offsetX + x * scale;
        const float top = offsetY + y * scale;
        const float right = left + width * scale;
        const float bottom = top + height * scale;
        renderer.Triangle(left, top, right, top, right, bottom, red, green, blue, alpha);
        renderer.Triangle(left, top, right, bottom, left, bottom, red, green, blue, alpha);
    };

    const float ratio = (std::max)(0.f, (std::min)(1.f, health / maximum));
    rectangle(440.f, 150.f, 400.f, 58.f, .035f, .035f, .055f, .96f);
    rectangle(440.f, 150.f, 4.f, 58.f, 1.f, .76f, .39f);
    renderer.Text(offsetX + 456.f * scale, offsetY + 174.f * scale, name,
                  17.f * scale, 1.f, .82f, .88f);
    rectangle(456.f, 184.f, 368.f, 12.f, .18f, .18f, .23f);
    rectangle(456.f, 184.f, 368.f * ratio, 12.f, .93f, .36f, .58f);
}
} // namespace BossHealthHud
