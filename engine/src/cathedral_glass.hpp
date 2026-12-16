#pragma once

// Include after the OpenGL declarations. Keep the glass palette stable when
// the camera moves or the renderer changes its submission order.
inline void cathedralGlassColor(int bay, int row) {
    // Adjacent bays alternate between cobalt and azure. A staggered cycle
    // of brighter panes avoids a continuous stripe across the entire nave.
    const unsigned column = static_cast<unsigned>(bay);
    const unsigned band = static_cast<unsigned>(row);
    const float azure = (column & 1u) ? 0.065f : 0.0f;
    constexpr float light[] = {0.83f, 0.95f, 1.0f, 0.89f};
    const float gain = light[(band + (column >> 1u) + column) & 3u];
    glColor3f(0.115f * gain, (0.445f + azure) * gain, 0.955f * gain);
}
