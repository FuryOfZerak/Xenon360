// Xenon360 - milestone 1: app shell
// Opens a full-screen window, draws with Direct3D 11, and reads the controller.
// Press A, B, X or Y to change the screen color.

#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_2.h>

using namespace Windows::ApplicationModel::Core;
using namespace Windows::ApplicationModel::Activation;
using namespace Windows::UI::Core;
using namespace Windows::Foundation;
using namespace Windows::Gaming::Input;
using Microsoft::WRL::ComPtr;

namespace Xenon360
{
    ref class App sealed : public IFrameworkView
    {
    public:
        virtual void Initialize(CoreApplicationView^ view)
        {
            view->Activated += ref new TypedEventHandler<CoreApplicationView^, IActivatedEventArgs^>(this, &App::OnActivated);
        }

        virtual void SetWindow(CoreWindow^ window)
        {
            window->Closed += ref new TypedEventHandler<CoreWindow^, CoreWindowEventArgs^>(this, &App::OnClosed);
            CreateGraphics(window);
        }

        virtual void Load(Platform::String^) {}

        virtual void Run()
        {
            while (!m_closed)
            {
                CoreWindow::GetForCurrentThread()->Dispatcher->ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                ReadController();
                Render();
            }
        }

        virtual void Uninitialize() {}

    private:
        bool m_closed = false;
        float m_color[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
        ComPtr<ID3D11Device> m_device;
        ComPtr<ID3D11DeviceContext> m_context;
        ComPtr<IDXGISwapChain1> m_swapChain;
        ComPtr<ID3D11RenderTargetView> m_rtv;

        void OnActivated(CoreApplicationView^, IActivatedEventArgs^)
        {
            CoreWindow::GetForCurrentThread()->Activate();
        }

        void OnClosed(CoreWindow^, CoreWindowEventArgs^)
        {
            m_closed = true;
        }

        void CreateGraphics(CoreWindow^ window)
        {
            D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
            D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                levels, 2, D3D11_SDK_VERSION, &m_device, nullptr, &m_context);

            ComPtr<IDXGIDevice1> dxgiDevice;
            m_device.As(&dxgiDevice);
            ComPtr<IDXGIAdapter> adapter;
            dxgiDevice->GetAdapter(&adapter);
            ComPtr<IDXGIFactory2> factory;
            adapter->GetParent(IID_PPV_ARGS(&factory));

            DXGI_SWAP_CHAIN_DESC1 desc = {};
            desc.Width = 1920;
            desc.Height = 1080;
            desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 2;
            desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            desc.Scaling = DXGI_SCALING_STRETCH;

            factory->CreateSwapChainForCoreWindow(m_device.Get(), reinterpret_cast<IUnknown*>(window),
                &desc, nullptr, &m_swapChain);

            ComPtr<ID3D11Texture2D> backBuffer;
            m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
            m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_rtv);
        }

        void SetColor(float r, float g, float b)
        {
            m_color[0] = r; m_color[1] = g; m_color[2] = b;
        }

        void ReadController()
        {
            auto pads = Gamepad::Gamepads;
            if (pads->Size == 0) return;

            GamepadReading reading = pads->GetAt(0)->GetCurrentReading();
            unsigned int b = static_cast<unsigned int>(reading.Buttons);

            if (b & static_cast<unsigned int>(GamepadButtons::A)) SetColor(0.06f, 0.49f, 0.06f); // green
            if (b & static_cast<unsigned int>(GamepadButtons::B)) SetColor(0.75f, 0.1f, 0.1f);   // red
            if (b & static_cast<unsigned int>(GamepadButtons::X)) SetColor(0.1f, 0.3f, 0.8f);    // blue
            if (b & static_cast<unsigned int>(GamepadButtons::Y)) SetColor(0.9f, 0.75f, 0.1f);   // yellow
        }

        void Render()
        {
            if (!m_rtv) return;
            m_context->ClearRenderTargetView(m_rtv.Get(), m_color);
            m_swapChain->Present(1, 0);
        }
    };

    ref class AppSource sealed : public IFrameworkViewSource
    {
    public:
        virtual IFrameworkView^ CreateView() { return ref new App(); }
    };
}

[Platform::MTAThread]
int main(Platform::Array<Platform::String^>^)
{
    CoreApplication::Run(ref new Xenon360::AppSource());
    return 0;
}
