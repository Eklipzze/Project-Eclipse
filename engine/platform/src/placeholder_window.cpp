// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/window.h>

#include <algorithm>

namespace eclipse::platform {

    namespace {

        // The resolutions of the pretend display, smallest first.
        const std::vector<Size> kDisplayResolutions{{1280, 720}, {1920, 1080}, {2560, 1440}};

        bool isSupported(Size resolution, WindowMode mode)
        {
            if (mode != WindowMode::Fullscreen) {
                return resolution.width > 0 && resolution.height > 0;
            }
            return std::find(kDisplayResolutions.begin(), kDisplayResolutions.end(), resolution)
                != kDisplayResolutions.end();
        }

        class PlaceholderWindow final : public Window {
        public:
            explicit PlaceholderWindow(const WindowSettings& settings) 
                : m_settings(settings), m_windowedSize(settings.resolution) 
            {
                if (settings.mode == WindowMode::Borderless) {
                    m_settings.resolution = kDisplayResolutions.back();
                }
            }

            void processEvents() override {}
            bool closeRequested() const override {  return false;  }
            void swapBuffers() override {}

            Size sizeInPixels() const override {  return m_settings.resolution;  }

            WindowMode mode() const override {  return m_settings.mode;  }

            Result<void> setMode(WindowMode mode) override
            {
                if (m_settings.mode == WindowMode::Windowed) {
                    m_windowedSize = m_settings.resolution;
                }

                if (mode == WindowMode::Windowed) {
                    m_settings.resolution = m_windowedSize;
                } else if (mode == WindowMode::Borderless || !isSupported(m_settings.resolution, mode)) {
                    m_settings.resolution = kDisplayResolutions.back();
                }
                m_settings.mode = mode;
                return {};
            }

            std::vector<Size> availableResolutions() const override
            {
                return kDisplayResolutions;
            }

            Result<void> setResolution(Size resolution) override
            {
                if (m_settings.mode == WindowMode::Borderless) {
                    return Error{"Borderless mode always uses the display's own resolution"};
                }
                if (!isSupported(resolution, m_settings.mode)) {
                    return Error{"The window mode does not support this resolution"};
                }
                m_settings.resolution = resolution;
                return {};
            }

            bool vsync() const override {  return m_settings.vsync;  }

            Result<void> setVsync(bool enabled) override
            {
                m_settings.vsync = enabled;
                return {};
            }

            GlLoader glLoader() const override {  return nullptr;  }

        private:
            WindowSettings m_settings;  // the resolution is the current size
            Size m_windowedSize;        // restored when changing back to Windowed
        };
    } // namespace

    Result<std::unique_ptr<Window>> createPlaceholderWindow(const WindowSettings& settings)
    {
        if (!isSupported(settings.resolution, settings.mode)) {
            return Error{"The window mode does not support this resolution"};
        }
        return std::unique_ptr<Window>(
            std::make_unique<PlaceholderWindow>(settings)
        );
    }
} // namespace eclipse::platform
