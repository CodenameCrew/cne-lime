#include "SDLWindow.h"

#include "bindings/opengl/OpenGLBindings.h"
#include "SDLApplication.h"
#include "system/System.h"

#include <cstring>
#include <vector>
// #include <memory>

#ifdef LIME_IMGUI
#include "imgui.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "imgui_internal.h"
#endif

namespace lime
{

	struct GLContextRequest
	{
		int profile;
		int major;
		int minor;
		int flags;
	};

	/*struct SharedGLContext {

		SDL_GLContext context;
		int flags;
		int uses;

	};*/

	SystemCursor SDLWindow::currentCursor = DEFAULT;

	static GLContextRequest lastGLContextReq;
	// static std::vector<SharedGLContext> sharedContexts;
	static bool firstWindow = true;

#ifdef LIME_IMGUI
	bool imguiUseOpenGL2 = false;

	static void imguiRenderDrawData()
	{
		if (imguiUseOpenGL2)
		{
			// The OpenGL2 backend does not unbind shaders or buffers itself
			GLint program = 0, vao = 0, arrayBuffer = 0, elementBuffer = 0, activeTexture = 0;

			if (glBindVertexArray)
			{
				glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
				glBindVertexArray(0);
			}
			if (glBindBuffer)
			{
				glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer);
				glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementBuffer);
				glBindBuffer(GL_ARRAY_BUFFER, 0);
				glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
			}
			if (glUseProgram)
			{
				glGetIntegerv(GL_CURRENT_PROGRAM, &program);
				glUseProgram(0);
			}
			if (glActiveTexture)
			{
				glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
				glActiveTexture(GL_TEXTURE0);
			}

			ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

			if (glActiveTexture) glActiveTexture(activeTexture);
			if (glUseProgram) glUseProgram(program);
			if (glBindBuffer) glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer);
			if (glBindVertexArray) glBindVertexArray(vao);
			if (glBindBuffer) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);
		}
		else
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}
#endif

	SDL_PixelFormat getSDLPixelFormat(PixelFormat pixelFormat, bool bigEndian)
	{
		switch (pixelFormat)
		{
			case ARGB32:

				return bigEndian ? SDL_PIXELFORMAT_ARGB8888 : SDL_PIXELFORMAT_BGRA8888;

			case BGRA32:

				return bigEndian ? SDL_PIXELFORMAT_BGRA8888 : SDL_PIXELFORMAT_ARGB8888;

			default:

				return bigEndian ? SDL_PIXELFORMAT_RGBA8888 : SDL_PIXELFORMAT_ABGR8888;
		}
	}

	void applyContextFlags(int flags)
	{
		if (flags & WINDOW_FLAG_DEPTH_BUFFER)
		{
			SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 32 - ((flags & WINDOW_FLAG_STENCIL_BUFFER) ? 8 : 0));
		}

		if (flags & WINDOW_FLAG_STENCIL_BUFFER)
		{
			SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		}

		if (flags & WINDOW_FLAG_HW_AA_HIRES)
		{
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, true);
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
		}
		else if (flags & WINDOW_FLAG_HW_AA)
		{
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, true);
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 2);
		}

		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, (flags & WINDOW_FLAG_COLOR_DEPTH_32_BIT) ? 8 : 0);

		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

		if (!firstWindow) SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
	}

	SDL_WindowFlags sanitizeWindowFlags(SDL_WindowFlags flags, const GLContextRequest contextRequest)
	{
#ifdef LIME_OPENGL_GL
		// Assuming that computers that only can support up to OpenGL 2.1? can't create transparent window
		// But it's probably not true so i'll probably have to check later but for now hopefully this works
		if (contextRequest.major < 3)
		{
			if (flags & SDL_WINDOW_TRANSPARENT) flags &= ~SDL_WINDOW_TRANSPARENT;
		}
#endif

		return flags;
	}

	int sanitizeContextFlags(int flags, const GLContextRequest contextRequest, bool multiSamplesAllowed)
	{
#ifdef LIME_OPENGL_GL
		// This too (related to comments on sanitizeWindowFlags about transparent window)
		if (contextRequest.major < 3)
		{
			if (flags & WINDOW_FLAG_COLOR_DEPTH_32_BIT) flags &= ~WINDOW_FLAG_COLOR_DEPTH_32_BIT;
		}
#endif

		if (!multiSamplesAllowed)
		{
			if (flags & WINDOW_FLAG_HW_AA_HIRES) flags &= ~WINDOW_FLAG_HW_AA_HIRES;
			if (flags & WINDOW_FLAG_HW_AA) flags &= ~WINDOW_FLAG_HW_AA;
		}

		return flags;
	}

	SDLWindow::SDLWindow(Application *application, int width, int height, int flags, const char *title)
	{
		context = 0;

#ifdef LIME_IMGUI
		isPrimaryImGuiWindow = false;
#endif

		currentApplication = application;

		this->flags = flags;

		SDL_WindowFlags sdlWindowFlags = SDL_WINDOW_OPENGL;

#ifdef LIME_OPENGL_GL
		// So users can just run the app with set LIME_NO_WINDOW_TRANSPARENT=true to run without per-pixel transparency
		bool transparentAllowed = !SDL_GetHintBoolean("LIME_NO_WINDOW_TRANSPARENT", false);
#endif

		if (flags & WINDOW_FLAG_FULLSCREEN) sdlWindowFlags |= SDL_WINDOW_FULLSCREEN;
		if (flags & WINDOW_FLAG_RESIZABLE) sdlWindowFlags |= SDL_WINDOW_RESIZABLE;
		if (flags & WINDOW_FLAG_BORDERLESS) sdlWindowFlags |= SDL_WINDOW_BORDERLESS;
		if (flags & WINDOW_FLAG_ALLOW_HIGHDPI) sdlWindowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
		if (flags & WINDOW_FLAG_HIDDEN) sdlWindowFlags |= SDL_WINDOW_HIDDEN;
		if (flags & WINDOW_FLAG_MINIMIZED) sdlWindowFlags |= SDL_WINDOW_MINIMIZED;
		if (flags & WINDOW_FLAG_MAXIMIZED) sdlWindowFlags |= SDL_WINDOW_MAXIMIZED;
		if (flags & WINDOW_FLAG_ALWAYS_ON_TOP) sdlWindowFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
#ifdef LIME_OPENGL_GL
		if (flags & WINDOW_FLAG_TRANSPARENT && transparentAllowed) sdlWindowFlags |= SDL_WINDOW_TRANSPARENT;
#endif

		int contextFlags = 0;
		if (flags & WINDOW_FLAG_DEPTH_BUFFER) contextFlags |= WINDOW_FLAG_DEPTH_BUFFER;
		if (flags & WINDOW_FLAG_STENCIL_BUFFER) contextFlags |= WINDOW_FLAG_STENCIL_BUFFER;
		if (flags & WINDOW_FLAG_HW_AA_HIRES) contextFlags |= WINDOW_FLAG_HW_AA_HIRES;
		if (flags & WINDOW_FLAG_HW_AA) contextFlags |= WINDOW_FLAG_HW_AA;
#ifdef LIME_OPENGL_GL
		if (flags & WINDOW_FLAG_COLOR_DEPTH_32_BIT && transparentAllowed) contextFlags |= WINDOW_FLAG_COLOR_DEPTH_32_BIT;
#endif

		SDL_PropertiesID props = SDL_CreateProperties();
		
		if (title && (*title))
		{
			SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title);
		}

		SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width);
		SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height);

		bool isContextShared = false;

		auto createGLContext = [&](const SDL_WindowFlags sdlWindowFlags, const int contextFlags, const GLContextRequest &contextRequest) -> bool
		{
			SDL_GL_ResetAttributes();

			applyContextFlags(sanitizeContextFlags(contextFlags, contextRequest, true));

			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, contextRequest.profile);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, contextRequest.major);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, contextRequest.minor);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, contextRequest.flags);
			SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, contextRequest.major > 1 || contextRequest.minor > 1); // Assume 1.1 is just requesting GDI Generic Driver

			SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, sanitizeWindowFlags(sdlWindowFlags, contextRequest) | SDL_WINDOW_HIDDEN);

			sdlWindow = SDL_CreateWindowWithProperties(props);
			if (!sdlWindow) return false;

			context = SDL_GL_CreateContext(sdlWindow);
			if (context)
			{
				GLContextRequest _contextRequest = contextRequest;

				PFNGLGETSTRINGPROC glGetStringFunc = (PFNGLGETSTRINGPROC)SDL_GL_GetProcAddress("glGetString");

				if (glGetStringFunc)
				{
					const char *version = (const char *)glGetStringFunc(GL_VERSION);
					int major = 0, minor = 0;

					// Apparently some drivers can just have really old gl version be accepted as 4.1, thats just awesome...
					if (version && SDL_sscanf(version, "%d.%d", &major, &minor) == 2
						&& (major != _contextRequest.major || minor != _contextRequest.minor))
					{
						if (major < 3 || (major == 3 && minor < 2)) _contextRequest.profile = 0;
						_contextRequest.major = major;
						_contextRequest.minor = minor;
					}
				}

				if (glGetStringFunc || _contextRequest.major < 3)
				{
					lastGLContextReq = _contextRequest;

					if (!(sdlWindowFlags & SDL_WINDOW_HIDDEN))
						SDL_ShowWindow(sdlWindow);

					return true;
				}

				SDL_GL_DestroyContext(context);
				context = 0;
			}

			SDL_DestroyWindow(sdlWindow);
			SDL_FlushEvents(SDL_EVENT_WINDOW_FIRST, SDL_EVENT_WINDOW_LAST);
			sdlWindow = 0;

			return false;
		};

		if (lastGLContextReq.major > 0)
		{
			createGLContext(sdlWindowFlags, contextFlags, lastGLContextReq);
		}
		else
		{
			const char *forcedGLVersion = SDL_GetHint("LIME_GL_VERSION");
			int major, minor;

			if (forcedGLVersion && SDL_sscanf(forcedGLVersion, "%d.%d", &major, &minor) == 2)
			{
				bool useCore = (major > 3 || (major == 3 && minor >= 2));
				createGLContext(sdlWindowFlags, contextFlags,
					{useCore ? SDL_GL_CONTEXT_PROFILE_CORE : 0, major, minor, useCore ? SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG : 0});
			}
			else
			{
				static const GLContextRequest contextRequests[] = {

#ifdef LIME_OPENGL_GL
#ifdef HX_MACOS
					{SDL_GL_CONTEXT_PROFILE_CORE, 4, 1, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG},
					{SDL_GL_CONTEXT_PROFILE_CORE, 3, 2, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG},
#else
					//{SDL_GL_CONTEXT_PROFILE_CORE, 4, 6, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG},
					{SDL_GL_CONTEXT_PROFILE_CORE, 4, 1, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG},
					{SDL_GL_CONTEXT_PROFILE_CORE, 3, 3, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG},
#endif
					{SDL_GL_CONTEXT_PROFILE_COMPATIBILITY, 2, 1, 0},
					//{SDL_GL_CONTEXT_PROFILE_COMPATIBILITY, 1, 1, 0},
#elif LIME_OPENGL_GLES2
					{SDL_GL_CONTEXT_PROFILE_ES, 3, 0, 0},
					{SDL_GL_CONTEXT_PROFILE_ES, 2, 0, 0},
#endif

				};

				for (const GLContextRequest &contextRequest : contextRequests)
				{
					if (createGLContext(sdlWindowFlags, contextFlags, contextRequest))
						break;
				}
			}
		}

		SDL_DestroyProperties(props);

		if (!sdlWindow)
		{
#if defined(IPHONE)
			printf("Could not create SDL Window: %s\n", SDL_GetError());
#else
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Could not create SDL Window, potentially missing OpenGL 2.0+ compatible driver", SDL_GetError(), NULL);
#endif

			return;
		}

		if (context && SDL_GL_MakeCurrent(sdlWindow, context))
		{
			SetVSyncMode((flags & WINDOW_FLAG_VSYNC) ? WINDOW_VSYNC_ON : WINDOW_VSYNC_OFF);

			OpenGLBindings::Init();

#if defined(IPHONE)
			SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);
			OpenGLBindings::defaultFramebuffer = (int)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER, 0);
			OpenGLBindings::defaultRenderbuffer = (int)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_UIKIT_OPENGL_RENDERBUFFER_NUMBER, 0);
#endif

			if (!isContextShared && lastGLContextReq.profile != SDL_GL_CONTEXT_PROFILE_COMPATIBILITY
				&& (lastGLContextReq.major > 3 || (lastGLContextReq.major == 3 && lastGLContextReq.minor >= 2))
				&& glGenVertexArrays && glBindVertexArray)
			{
				GLuint vao = 0;
				glGenVertexArrays(1, &vao);
				if (vao != 0) glBindVertexArray(vao);
			}

			glDisable(GL_FRAMEBUFFER_SRGB);

#ifdef LIME_IMGUI
			isPrimaryImGuiWindow = firstWindow;
			if (isPrimaryImGuiWindow)
			{
				IMGUI_CHECKVERSION();
				ImGui::CreateContext();
				ImGuiIO &io = ImGui::GetIO();
				io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
				io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
				io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
				io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
				io.ConfigErrorRecoveryEnableAssert = false;

				ImGui_ImplSDL3_InitForOpenGL(sdlWindow, context);

				if (lastGLContextReq.major <= 2)
				{
					imguiUseOpenGL2 = true;
					ImGui_ImplOpenGL2_Init();
				}
				else
				{
					bool hasGLSL150 = lastGLContextReq.major > 3 || (lastGLContextReq.major == 3 && lastGLContextReq.minor >= 2);
					ImGui_ImplOpenGL3_Init(hasGLSL150 ? "#version 150" : "#version 130");
				}
			}
#endif

			((SDLApplication *)currentApplication)->RegisterWindow(this);

			firstWindow = false;
		}
		else
		{
#if defined(IPHONE)
			printf("Could not create SDL GL Context: %s\n", SDL_GetError());
#else
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Could not create SDL GL Context", SDL_GetError(), sdlWindow);
#endif

			if (sdlWindow)
			{
				SDL_DestroyWindow(sdlWindow);
				sdlWindow = 0;
			}

			if (context)
			{
				bool found = false;

				/*auto pSharedContext = sharedContexts.begin();
				while (pSharedContext != sharedContexts.end()) {

					if (pSharedContext->context == context) {

						if (--(pSharedContext->uses) <= 0) {

							SDL_GL_DestroyContext (context);

						}

						context = 0;
						break;

					} else {

						pSharedContext++;

					}

				}*/

				if (!found)
				{
					SDL_GL_DestroyContext(context);
					context = 0;
				}
			}
		}
	}

	SDLWindow::~SDLWindow()
	{
#if LIME_IMGUI
		if (isPrimaryImGuiWindow)
		{
			if (imguiUseOpenGL2) ImGui_ImplOpenGL2_Shutdown();
			else ImGui_ImplOpenGL3_Shutdown();

			ImGui_ImplSDL3_Shutdown();
			ImGui::DestroyContext();
		}
#endif

		if (sdlWindow)
		{
			SDL_DestroyWindow(sdlWindow);
			sdlWindow = 0;
		}

		if (context)
		{
			bool found = false;

			/*auto pSharedContext = sharedContexts.begin();
			while (pSharedContext != sharedContexts.end()) {

				if (pSharedContext->context == context) {

					if (--(pSharedContext->uses) <= 0) {

						SDL_GL_DestroyContext (context);
						sharedContexts.erase(pSharedContext);

					}

					context = 0;
					break;

				} else {

					pSharedContext++;

				}

			}*/

			if (!found)
			{
				SDL_GL_DestroyContext(context);
				context = 0;
			}
		}
	}

	int SDLWindow::Alert(int type, const char *message, const char *title, const char **buttons, int count)
	{
		SDL_MessageBoxFlags flags = SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;

		switch (type)
		{
			case 0:
				flags |= SDL_MESSAGEBOX_ERROR;
				break;

			case 1:
				flags |= SDL_MESSAGEBOX_WARNING;
				break;

			case 2:
				flags |= SDL_MESSAGEBOX_INFORMATION;
				break;
		}

		SDL_MessageBoxData data;
		SDL_zero(data);
		data.flags = flags;
		data.title = title;
		data.message = message;
		data.window = sdlWindow;

		std::vector<SDL_MessageBoxButtonData> sdlButtons;

		sdlButtons.reserve(count);

		if (count == 1)
		{
			SDL_MessageBoxButtonData button;
			button.flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
			button.buttonID = 0;
			button.text = buttons[0];
			sdlButtons.push_back(button);
		}
		else
		{
			for (int i = 0; i < count; ++i)
			{
				SDL_MessageBoxButtonData button;
				SDL_zero(button);
				button.buttonID = i;
				button.text = buttons[i];
				sdlButtons.push_back(button);
			}
		}

		data.numbuttons = sdlButtons.size();
		data.buttons = sdlButtons.data();

		int buttonID;

		if (!SDL_ShowMessageBox(&data, &buttonID))
		{
			buttonID = -1;
		}

		return buttonID;
	}

	bool SDLWindow::SetVSyncMode(int mode)
	{
		bool result = SDL_GL_SetSwapInterval(mode);

		if (result)
		{
			FramePacer *framePacer = SDLApplication::GetFramePacer();

			if (framePacer)
				framePacer->RefreshSwapInterval();
		}

		return result;
	}

	bool SDLWindow::SetFramePacerMode(int mode)
	{
		FramePacer *framePacer = SDLApplication::GetFramePacer();

		if (!framePacer)
			return false;

		framePacer->SetMode(mode);

		return true;
	}

	void SDLWindow::Close()
	{
		if (sdlWindow)
		{
			SDL_DestroyWindow(sdlWindow);
			sdlWindow = 0;
		}
	}

	bool SDLWindow::SetVisible(bool visible)
	{
		if (visible)
		{
			SDL_ShowWindow(sdlWindow);
		}
		else
		{
			SDL_HideWindow(sdlWindow);
		}

		return !(SDL_GetWindowFlags(sdlWindow) & SDL_WINDOW_HIDDEN);
	}

	void SDLWindow::ContextFlip()
	{
		if (context)
		{
#ifdef LIME_IMGUI
			if (isPrimaryImGuiWindow)
			{
				if (ImGui::GetCurrentContext()->WithinFrameScope)
				{
					ImGui::Render();
					imguiRenderDrawData();
				}
			}
#endif

			FramePacer *framePacer = SDLApplication::GetFramePacer();
			bool bound = framePacer && framePacer->IsBoundWindow(sdlWindow);

			if (bound)
			{
				// submit before the pacer waits, so the GPU works during the wait;
				// an ungated swap flushes itself
				if (framePacer->IsGated())
				{
					glFlush();
				}

				framePacer->WaitSwap();
				framePacer->OnSwapBegin();

				SDL_GL_SwapWindow(sdlWindow);

				framePacer->OnSwapEnd(SDL_GetTicksNS());
			}
			else
			{
				SDL_GL_SwapWindow(sdlWindow);
			}
		}
	}

	void SDLWindow::ContextMakeCurrent()
	{
		if (sdlWindow && context)
		{
			SDL_GL_MakeCurrent(sdlWindow, context);
		}
	}

	void SDLWindow::Focus()
	{
		SDL_RaiseWindow(sdlWindow);
	}

	void *SDLWindow::GetHandle()
	{
		SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);

#if defined(SDL_VIDEO_DRIVER_WINDOWS)
		void *hwnd = nullptr;
		SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, &hwnd);
		return hwnd;
#elif defined(SDL_VIDEO_DRIVER_X11)
		unsigned long x11win = 0;
		SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, &x11win);
		return (void *)(uintptr_t)x11win;
#elif defined(SDL_VIDEO_DRIVER_WAYLAND)
		void *wlSurface = nullptr;
		SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, &wlSurface);
		return wlSurface;
#elif defined(SDL_VIDEO_DRIVER_ANDROID)
		void *native = nullptr;
		SDL_GetPointerProperty(props, SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, &native);
		return native;
#elif defined(SDL_VIDEO_DRIVER_COCOA)
		void *cocoa = nullptr;
		SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, &cocoa);
		return cocoa;
#else
		return nullptr;
#endif
	}

	void *SDLWindow::GetContext()
	{
		return context;
	}

	int SDLWindow::GetDisplay()
	{
		return SDL_GetDisplayForWindow(sdlWindow);
	}

	void SDLWindow::GetDisplayMode(DisplayMode *displayMode)
	{
		const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(sdlWindow));

		displayMode->width = mode->w;
		displayMode->height = mode->h;

		switch (mode->format)
		{
			case SDL_PIXELFORMAT_ARGB8888:

				displayMode->pixelFormat = ARGB32;
				break;

			case SDL_PIXELFORMAT_BGRA8888:
			case SDL_PIXELFORMAT_BGRX8888:

				displayMode->pixelFormat = BGRA32;
				break;

			default:

				displayMode->pixelFormat = RGBA32;
		}

		displayMode->refreshRate = mode->refresh_rate;
	}

	int SDLWindow::GetHeight()
	{
		int width;
		int height;

#ifndef IPHONE
		SDL_GetWindowSize(sdlWindow, &width, &height);
#else
		SDL_GetWindowSizeInPixels(sdlWindow, &width, &height);
#endif

		return height;
	}

	uint32_t SDLWindow::GetID()
	{
		return SDL_GetWindowID(sdlWindow);
	}

	bool SDLWindow::GetMouseLock()
	{
		return SDL_GetWindowRelativeMouseMode(sdlWindow);
	}

	float SDLWindow::GetOpacity()
	{
		return SDL_GetWindowOpacity(sdlWindow);
	}

	double SDLWindow::GetScale()
	{
#ifndef IPHONE
		return SDL_GetWindowPixelDensity(sdlWindow);
#else
		return 1;
#endif
	}

	bool SDLWindow::GetTextInputEnabled()
	{
		return SDL_TextInputActive(sdlWindow);
	}

	int SDLWindow::GetWidth()
	{
		int width;
		int height;

#ifndef IPHONE
		SDL_GetWindowSize(sdlWindow, &width, &height);
#else
		SDL_GetWindowSizeInPixels(sdlWindow, &width, &height);
#endif

		return width;
	}

	int SDLWindow::GetX()
	{
		int x;
		int y;

		SDL_GetWindowPosition(sdlWindow, &x, &y);

		return x;
	}

	int SDLWindow::GetY()
	{
		int x;
		int y;

		SDL_GetWindowPosition(sdlWindow, &x, &y);

		return y;
	}

	void SDLWindow::Move(int x, int y)
	{
		SDL_SetWindowPosition(sdlWindow, x, y);
	}

	void SDLWindow::ReadPixels(ImageBuffer *buffer, Rectangle *rect)
	{
		if (context)
		{
			// TODO
		}
	}

	void SDLWindow::Resize(int width, int height)
	{
		SDL_SetWindowSize(sdlWindow, width, height);
	}

	void SDLWindow::SetMinimumSize(int width, int height)
	{
		SDL_SetWindowMinimumSize(sdlWindow, width, height);
	}

	void SDLWindow::SetMaximumSize(int width, int height)
	{
		SDL_SetWindowMaximumSize(sdlWindow, width, height);
	}

	bool SDLWindow::SetBorderless(bool borderless)
	{
		SDL_SetWindowBordered(sdlWindow, !borderless);
		return borderless;
	}

	void SDLWindow::SetCursor(SystemCursor cursor)
	{
		if (cursor != currentCursor)
		{
			if (currentCursor == HIDDEN)
			{
				SDL_ShowCursor();
			}

			switch (cursor)
			{
				case HIDDEN:

					SDL_HideCursor();
					break;

				default:

					SDL_SetCursor((SDL_Cursor *)Cursor::GetSystemCursor(cursor));
					break;
			}

			currentCursor = cursor;
		}
	}

	void SDLWindow::SetDisplayMode(DisplayMode *displayMode)
	{
		if (!displayMode)
		{
			SDL_SetWindowFullscreenMode(sdlWindow, NULL);
			return;
		}

		SDL_PixelFormat pixelFormat = getSDLPixelFormat(displayMode->pixelFormat, true);

		SDL_DisplayMode mode = {static_cast<SDL_DisplayID>(GetDisplay()), pixelFormat, displayMode->width, displayMode->height, (float)(SDL_GetDesktopDisplayMode(1)->pixel_density), (float)(displayMode->refreshRate), 0, 0};

		if (SDL_SetWindowFullscreenMode(sdlWindow, &mode))
		{
			if (SDL_GetWindowFlags(sdlWindow) & SDL_WINDOW_FULLSCREEN)
			{
				SDL_SetWindowFullscreen(sdlWindow, true);
			}
		}
	}

	bool SDLWindow::SetFullscreen(bool fullscreen)
	{
		SDL_SetWindowFullscreen(sdlWindow, fullscreen);
		return fullscreen;
	}

	void SDLWindow::SetIcons(unsigned int n, ImageBuffer **imageBuffers)
	{
		if (n == 0)
		{
			SDL_SetWindowIcon(sdlWindow, NULL);
			return;
		}

		std::vector<SDL_Surface *> surfaces;
		SDL_Surface *mainSurface = 0;
		surfaces.reserve(n);

		for (unsigned int i = 0; i < n; ++i)
		{
			ImageBuffer *imageBuffer = imageBuffers[i];

			SDL_Surface *surface = SDL_CreateSurfaceFrom(imageBuffer->width, imageBuffer->height, getSDLPixelFormat(imageBuffer->format, false),
				imageBuffer->data->buffer->b, imageBuffer->Stride());

			if (surface)
			{
				surfaces.push_back(surface);

				if (!mainSurface || (surface->w > surface->h ? surface->w : surface->h) > (mainSurface->w > mainSurface->h ? mainSurface->w : mainSurface->h))
				{
					mainSurface = surface;
				}
			}
		}

		if (!mainSurface)
		{
			return;
		}

		for (SDL_Surface *surface : surfaces)
		{
			if (surface != mainSurface) SDL_AddSurfaceAlternateImage(mainSurface, surface);
		}

		SDL_SetWindowIcon(sdlWindow, mainSurface);

		for (SDL_Surface *surface : surfaces)
		{
			SDL_DestroySurface(surface);
		}
	}

	bool SDLWindow::SetMaximized(bool maximized)
	{
		if (maximized)
		{
			SDL_MaximizeWindow(sdlWindow);
		}
		else
		{
			SDL_RestoreWindow(sdlWindow);
		}

		return maximized;
	}

	bool SDLWindow::SetMinimized(bool minimized)
	{
		if (minimized)
		{
			SDL_MinimizeWindow(sdlWindow);
		}
		else
		{
			SDL_RestoreWindow(sdlWindow);
		}

		return minimized;
	}

	void SDLWindow::SetMouseLock(bool mouseLock)
	{
		if (mouseLock)
		{
			SDL_SetWindowRelativeMouseMode(sdlWindow, true);
		}
		else
		{
			SDL_SetWindowRelativeMouseMode(sdlWindow, false);
		}
	}

	void SDLWindow::SetOpacity(float opacity)
	{
		SDL_SetWindowOpacity(sdlWindow, opacity);
	}

	bool SDLWindow::SetResizable(bool resizable)
	{
		if (resizable)
		{
			SDL_SetWindowResizable(sdlWindow, true);
		}
		else
		{
			SDL_SetWindowResizable(sdlWindow, false);
		}

		return (SDL_GetWindowFlags(sdlWindow) & SDL_WINDOW_RESIZABLE);
	}

	void SDLWindow::SetTextInputEnabled(bool enabled)
	{
		if (enabled)
		{
			SDL_StartTextInput(sdlWindow);
		}
		else
		{
			SDL_StopTextInput(sdlWindow);
		}
	}

	void SDLWindow::SetTextInputRect(Rectangle *rect)
	{
		SDL_Rect bounds = {0, 0, 0, 0};

		if (rect)
		{
			bounds.x = rect->x;
			bounds.y = rect->y;
			bounds.w = rect->width;
			bounds.h = rect->height;
		}

		SDL_SetTextInputArea(sdlWindow, &bounds, 0);
	}

	const char *SDLWindow::SetTitle(const char *title)
	{
		SDL_SetWindowTitle(sdlWindow, title);

		return title;
	}

	bool SDLWindow::SetAlwaysOnTop(bool alwaysOnTop)
	{
		SDL_SetWindowAlwaysOnTop(sdlWindow, alwaysOnTop);

		return alwaysOnTop;
	}

	void SDLWindow::WarpMouse(int x, int y)
	{
		SDL_WarpMouseInWindow(sdlWindow, x, y);
	}

	Window *MakeWindow(Application *application, int width, int height, int flags, const char *title)
	{
		return new SDLWindow(application, width, height, flags, title);
	}

} // namespace lime
