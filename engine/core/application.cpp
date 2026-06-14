
#include "application.h"
#include <cassert>
#include "renderer/renderer.h"
#include <imgui.h>

namespace Man520 {

    SDL_Renderer* Application::sRenderer = nullptr;
    Application* Application::sInstance = nullptr;

    static GLuint compileShader(GLenum type, const char* src) {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);
        GLint ok;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            MAN520_CORE_ERROR("Shader compile error: {0}", log);
        }
        return shader;
    }

    static GLuint createQuadProgram() {
        const char* vs = R"(#version 450
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
out vec2 vUV;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    vUV = aUV;
})";
        const char* fs = R"(#version 450
in vec2 vUV;
out vec4 fragColor;
uniform sampler2D uTexture;
void main() {
    fragColor = texture(uTexture, vUV);
})";
        GLuint prog = glCreateProgram();
        glAttachShader(prog, compileShader(GL_VERTEX_SHADER, vs));
        glAttachShader(prog, compileShader(GL_FRAGMENT_SHADER, fs));
        glLinkProgram(prog);
        GLint ok;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
            MAN520_CORE_ERROR("Program link error: {0}", log);
        }
        return prog;
    }

    void Application::createCompositingResources() {
        glCreateTextures(GL_TEXTURE_2D, 1, &mCompositeTex);
        glTextureStorage2D(mCompositeTex, 1, GL_RGBA8, mWindowWidth, mWindowHeight);
        glTextureParameteri(mCompositeTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(mCompositeTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(mCompositeTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(mCompositeTex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        float verts[] = {
            -1.0f, -1.0f, 0.0f, 1.0f,
             1.0f, -1.0f, 1.0f, 1.0f,
             1.0f,  1.0f, 1.0f, 0.0f,
            -1.0f,  1.0f, 0.0f, 0.0f,
        };
        unsigned int idx[] = { 0, 1, 2, 0, 2, 3 };

        glCreateVertexArrays(1, &mQuadVAO);
        glCreateBuffers(1, &mQuadVBO);
        glNamedBufferStorage(mQuadVBO, sizeof(verts), verts, 0);
        glCreateBuffers(1, &mQuadEBO);
        glNamedBufferStorage(mQuadEBO, sizeof(idx), idx, 0);

        glVertexArrayVertexBuffer(mQuadVAO, 0, mQuadVBO, 0, 4 * (GLsizei)sizeof(float));
        glVertexArrayElementBuffer(mQuadVAO, mQuadEBO);

        glEnableVertexArrayAttrib(mQuadVAO, 0);
        glVertexArrayAttribFormat(mQuadVAO, 0, 2, GL_FLOAT, GL_FALSE, 0);
        glVertexArrayAttribBinding(mQuadVAO, 0, 0);

        glEnableVertexArrayAttrib(mQuadVAO, 1);
        glVertexArrayAttribFormat(mQuadVAO, 1, 2, GL_FLOAT, GL_FALSE, 2 * (GLsizei)sizeof(float));
        glVertexArrayAttribBinding(mQuadVAO, 1, 0);

        mCompositeProg = createQuadProgram();
        mPixels.resize(mWindowWidth * mWindowHeight * 4);
    }

    void Application::compositeSDL() {
        if (!sRenderer) return;
        SDL_Rect rect = { 0, 0, mWindowWidth, mWindowHeight };
        SDL_RenderReadPixels(sRenderer, &rect, SDL_PIXELFORMAT_ABGR8888, mPixels.data(), mWindowWidth * 4);

        mWindow->getGraphicsContext().makeCurrent();

        glTextureSubImage2D(mCompositeTex, 0, 0, 0, mWindowWidth, mWindowHeight, GL_RGBA, GL_UNSIGNED_BYTE, mPixels.data());

        glUseProgram(mCompositeProg);
        glBindTextureUnit(0, mCompositeTex);
        GLint loc = glGetUniformLocation(mCompositeProg, "uTexture");
        if (loc >= 0) glUniform1i(loc, 0);
        glBindVertexArray(mQuadVAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    }

    Application::Application(const char* title, int x, int y, int w, int h) : mTitle(title), mWindowX(x), mWindowY(y), mWindowWidth(w), mWindowHeight(h), mIsAppRunning(true), mDeltaTime(0), mMaxFrameRate(16) {
        MAN520_CORE_ASSERT(sInstance == nullptr, "Application has been instantiated!");
        sInstance = this;
        initialize();
        mImguiLayer = new ImguiLayer();
        pushOverlay(mImguiLayer);
    }

    Application::Application(const char* title, ApplicationCommandLineArgs args) : Application(title, 0, 0, 1280, 720) {
        mCommandLineArgs = args;
    }

    Application::~Application() {
        if (mCompositeProg) glDeleteProgram(mCompositeProg);
        if (mQuadEBO) glDeleteBuffers(1, &mQuadEBO);
        if (mQuadVBO) glDeleteBuffers(1, &mQuadVBO);
        if (mQuadVAO) glDeleteVertexArrays(1, &mQuadVAO);
        if (mCompositeTex) glDeleteTextures(1, &mCompositeTex);
        SDL_DestroyRenderer(sRenderer);
        SDL_Quit();
    }

    void Application::initialize() {
        Log::init();

        if(SDL_Init(SDL_INIT_VIDEO) < 0) {
            MAN520_CORE_ASSERT(false, std::string("Unable to initialize SDL video: ") + std::string(SDL_GetError()));
        } else {
            MAN520_CORE_INFO("SDL video system is ready to go!");      
        }
        
        mWindow = createScope<Window>(std::string(mTitle), mWindowWidth, mWindowHeight);
        Renderer::init();

        // Reset GL attributes to defaults before creating SDL_Renderer
        // (SDL2's OpenGL renderer expects a compatibility context, not our 4.5 core profile)
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
        sRenderer = SDL_CreateRenderer(mWindow->getSDLWindow(), -1, SDL_RENDERER_ACCELERATED);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        mWindow->getGraphicsContext().makeCurrent();
        createCompositingResources();
    }

    void Application::setEventCallback(std::function<void(void)> func) {
        mEventCallback = func;
    }

    void Application::setUpdateCallback(std::function<void(void)> func) {
        mUpdateCallback = func;
    }

    void Application::runLoop() {
        while(mIsAppRunning) {
            Uint32 start = SDL_GetTicks();
            dispatchSDLEvents();
            if(!mWindow->isMinimized()) {
                mWindow->getGraphicsContext().makeCurrent();
                //      SDL_RenderClear(sRenderer);
                RenderCommand::setClearColor({ 0.1f, 0.1f, 0.1f, 1 });
                RenderCommand::clear();
                //update layers
                for(auto layer : mLayerStack) {
                    layer->onUpdate();
                }

                compositeSDL();

                mImguiLayer->begin();
                {
                    for (Layer* layer : mLayerStack)
                        layer->onImguiRender();
                }
                mImguiLayer->end();


       //       SDL_RenderPresent(sRenderer);
                mWindow->onUpdate();               
                //todo: handle frame cap here
                mDeltaTime = SDL_GetTicks() - start;
                if(mDeltaTime < mMaxFrameRate) 
                    SDL_Delay(mMaxFrameRate - mDeltaTime);
            }
        }
    }

    void Application::dispatchSDLEvents() {
        SDL_PumpEvents();
        SDL_GetMouseState(&mMouseX, &mMouseY);
        SDL_Event event;
        while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, 0, SDL_LASTEVENT) == 1){
            switch(event.type) {
                case SDL_QUIT:
                    this->quit();
                    break;
                case SDL_WINDOWEVENT:
                    mWindow->handleEvent(event);
                    break;
                case SDL_KEYDOWN:
                    if((event.key.keysym.sym == SDLK_RCTRL || event.key.keysym.sym == SDLK_LCTRL) && event.key.keysym.sym == SDLK_f)
                        mWindow->fullScreenSwitch();
                    break;
             }

            for(auto it = mLayerStack.rbegin(); it != mLayerStack.rend(); it++) {
              MAN520_CORE_INFO("Order: {0}", (*it)->getName());
              if((*it)->onEvent(event)) {
                MAN520_CORE_INFO("Handled: {0}", (*it)->getName());
                break;
              }
            }
        }
    }


    SDL_Renderer* Application::getRenderer() {
        return sRenderer;
    }

    void Application::quit() {
        mIsAppRunning = false;
    }
    
    void Application::pushLayer(Layer* layer) {
        mLayerStack.pushLayer(layer);
    }
        
    void Application::pushOverlay(Layer* overlay) {
        mLayerStack.pushOverlay(overlay);
    }

    void Application::popLayer(Layer* layer) {
        mLayerStack.popLayer(layer);
    }
    
    void Application::popOverlay(Layer* overlay) {
        mLayerStack.popOverlay(overlay);
    }

}
