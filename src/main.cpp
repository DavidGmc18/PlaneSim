#include <glm/ext/matrix_double4x4.hpp>
#include <iostream>
#include <glad/glad.h>
#include <SDL2/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <format>

#include "rendering/Material.hpp"
#include "rendering/Shader.hpp"
#include "rendering/light.hpp"
#include "rendering/Model.hpp"
#include "rendering/TextureCache.hpp"
#include "rendering/TextRenderer.hpp"
#include "physics/Physics.hpp"
#include "world/World.hpp"
#include "physics/Wing.hpp"
#include "physics/Engine.hpp"
#include "physics/Joint.hpp"
#include "control/AircraftControls.hpp"
#include "camera/Camera.hpp"
#include "entity/Entity.hpp"
#include "entity/aircraft/AbstractAircraft.hpp"

#include "entity/aircraft/F16.hpp"
#include "entity/weapon/GBU31.hpp"

int w = 1280;
int h = 720;

float mouse_sensitivity = 0.1f;
float mouse_scroll_sensitivity = -1.0f;

bool view = false;

int main() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << '\n';
        return -1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 8);
    SDL_Window* window = SDL_CreateWindow("PlaneSim", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << '\n';
        return -1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    SDL_GL_SetSwapInterval(-1);
    // SDL_SetRelativeMouseMode(SDL_TRUE);

    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    std::cout << "Loading...\n";


    SDL_GameController* controller = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) {
                std::cout << "Opened controller: " << SDL_GameControllerName(controller) << '\n';
                break;
            }
        }
    }


    GLuint shader = compile_shader_program("shaders/default.vert", "shaders/default.frag");


    TextureCache tex_cache;


    ParallelLight sun(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.3f), glm::vec3(0.5f), glm::vec3(1.0f));


    std::vector<Entity*> entities;
    size_t target = 0;

    entities.push_back(new F16(tex_cache, glm::dvec3(0, 5.0, 1150.0)));
    // entities.push_back(new GBU31 (tex_cache, glm::dvec3(-4.225f, 5.59f, 1150.95f)));
    entities.push_back(new GBU31 (tex_cache, glm::dvec3(-3.220f, 5.58f, 1150.29f)));
    entities.push_back(new GBU31 (tex_cache, glm::dvec3( 3.220f, 5.58f, 1150.29f)));
    // entities.push_back(new GBU31 (tex_cache, glm::dvec3( 4.225f, 5.59f, 1150.95f)));

    // entities[0]->getJoints()[1]->connect(entities[1], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    // entities[0]->getJoints()[2]->connect(entities[2], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    // entities[0]->getJoints()[6]->connect(entities[3], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    // entities[0]->getJoints()[7]->connect(entities[4], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));

    entities[0]->getJoints()[2]->connect(entities[1], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    entities[0]->getJoints()[6]->connect(entities[2], glm::vec3(0.0f, 0.23f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));

    TerrainGenerator generator(67);
    World world(8192, generator, tex_cache);


    TextRenderer::init();
    TextRenderer text_renderer("assets/fonts/OpenSans-Regular.ttf", 18.0f, w, h);


    GLuint asphalt_diffuse = tex_cache.get("assets/asphalt/diffuse.jpg");
    GLuint asphalt_specular = tex_cache.getColor(glm::vec3(0.05f));
    GLuint asphalt_normal = tex_cache.get("assets/asphalt/normal.jpg");
    GLuint asphalt_shininess = tex_cache.get("assets/asphalt/shininess.jpg");
    GLuint asphalt_ao = tex_cache.getColor(glm::vec3(1.0f));

    Material asphalt = Material(asphalt_diffuse, asphalt_specular, asphalt_normal, asphalt_shininess, asphalt_ao, 1.0f);

    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;

    for (int i = 0; i <= 150; i++) {
        float z = -1200.0f + i * 16;
        float v = -375.0f + i * 5;
        vertices.push_back({-16, 0, z, 0, 1, 0, -5, v});
        vertices.push_back({  0, 0, z, 0, 1, 0,  0, v});
        vertices.push_back({ 16, 0, z, 0, 1, 0,  5, v});
    }

    for (unsigned i = 0; i < 150; i++) {
        unsigned a = 3 * i;
        triangles.push_back({a,     a + 4, a + 1});
        triangles.push_back({a,     a + 3, a + 4});
        triangles.push_back({a + 1, a + 5, a + 2});
        triangles.push_back({a + 1, a + 4, a + 5});
    }

    Mesh runway = Mesh(vertices, triangles, asphalt);


    GLuint asphalt_specular_paint = tex_cache.getColor(glm::vec3(0.1f));
    GLuint asphalt_diffuse_paint = tex_cache.get("assets/asphalt/diffuse_paint.jpg");

    Material asphalt_paint = Material(asphalt_diffuse_paint, asphalt_specular_paint, asphalt_normal, asphalt_shininess, asphalt_ao, 1.0f);

    std::vector<Vertex> vertices2 = {
        {-0.5, 0, -15, 0, 1, 0, -0.15625, -4.6875},
        { 0.5, 0, -15, 0, 1, 0,  0.15625, -4.6875},
        { 0.5, 0,  15, 0, 1, 0,  0.15625,  4.6875},
        {-0.5, 0,  15, 0, 1, 0, -0.15625,  4.6875}
    };
    std::vector<Triangle> triangles2 = {
        {0, 2, 1},
        {0, 3, 2}
    };
    
    Mesh marking = Mesh(vertices2, triangles2, asphalt_paint);

    
    AircraftControls controls;


    Camera camera;
    camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 1.0f, -5.1f), false, true));


    SDL_ShowWindow(window);

    float frame_start = SDL_GetTicks() / 1000.0f;
    bool running = true;
    bool isFullscreen = false;
    while (running) {    
        float now = SDL_GetTicks() / 1000.0f;
        float frame_time = now - frame_start;
        frame_start = now;

        SDL_Event event;
        while (SDL_PollEvent(&event) != 0) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;

                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_RESIZED) {
                        w = event.window.data1;
                        h = event.window.data2;
                        glViewport(0, 0, w, h);
                        text_renderer.onScreenResize(w, h);
                    } else if (event.window.event == SDL_WINDOWEVENT_DISPLAY_CHANGED) {
                        SDL_GL_SetSwapInterval(-1);
                    }
                    break;

                case SDL_KEYDOWN:
                    controls.onKeyDown(event.key.keysym.scancode);
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_F11:
                            isFullscreen = !isFullscreen;
                            SDL_SetWindowFullscreen(window, isFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                            SDL_GL_SetSwapInterval(-1);
                            break;

                        case SDL_SCANCODE_ESCAPE:
                            SDL_SetRelativeMouseMode(SDL_FALSE);
                            SDL_ShowCursor(SDL_ENABLE);
                            break;

                        case SDL_SCANCODE_C:
                            target++;
                            if (target >= entities.size()) {
                                target = 0;
                                if (!view) {
                                    camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 1.0f, -5.1f), false, true));
                                }
                            } else if (!view) {
                                camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 0.0f, 0.0f), false, true));
                            }
                            break;

                        case SDL_SCANCODE_V:
                            view = !view;
                            if (view) {
                                camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 0.0f, 0.0f), true, false));
                            } else {
                                if (target == 0) {
                                    camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 1.0f, -5.1f), false, true));
                                } else {
                                    camera.setCameraTransform(CameraTransform(glm::vec3(0.0f, 0.0f, 0.0f), false, true));
                                }
                            }
                            break;

                        default: break;
                    }
                    break;

                case SDL_KEYUP:
                    controls.onKeyUp(event.key.keysym.scancode);
                    break;

                case SDL_MOUSEBUTTONDOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        if (SDL_GetRelativeMouseMode() == SDL_FALSE) {
                            SDL_SetRelativeMouseMode(SDL_TRUE);
                        }
                    }
                    break;

                case SDL_MOUSEMOTION:
                    camera.rotate((float)event.motion.xrel * mouse_sensitivity, (float)event.motion.yrel * mouse_sensitivity);
                    break;
                    
                case SDL_MOUSEWHEEL:
                    camera.scroll((float)event.wheel.y * mouse_scroll_sensitivity);
                    break;

                case SDL_CONTROLLERAXISMOTION:
                    controls.onControllerAxis(event.caxis);
                    break;

                case SDL_CONTROLLERBUTTONDOWN:
                    controls.onControllerButtonDown((SDL_GameControllerButton)event.cbutton.button);
                    break;

                case SDL_CONTROLLERBUTTONUP:
                    controls.onControllerButtonUp((SDL_GameControllerButton)event.cbutton.button);
                    break;
            }
        }


        controls.update(frame_time);

        if (AbstractAircraft* aircraft = dynamic_cast<AbstractAircraft*>(entities[target])) {
            aircraft->control(&controls);
        }

        for (Entity* entity : entities) {
            if (entity) entity->update(&world, frame_time);
        }

        for (Entity* entity : entities) {
            if (entity) entity->solve(frame_time);
        }

        for (Entity* entity : entities) {
            if (entity) entity->apply(frame_time);
        }


        glDepthMask(GL_TRUE);
        glClearColor(0.3f, 0.5f, 0.7f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        camera.setTargetPosition(entities[target]->getPosition());
        camera.setTargetRotation(entities[target]->getOrientation());
        const ViewData view_data = camera.getViewData((float)w / (float)h);

        glUseProgram(shader);
        glUniform3f(glGetUniformLocation(shader, "cameraPos"), view_data.camera_pos.x, view_data.camera_pos.y, view_data.camera_pos.z);

    // Light
        sun.use(shader);
        Light::setCount(shader, 0);
        

    // Opaque rendering
        glEnable(GL_CULL_FACE);

        world.draw(shader, view_data.view_matrix, view_data.projection_matrix);

        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -1.0f);

        runway.render(shader, glm::translate(glm::mat4(1.0f), glm::vec3(0, 0.05, 0)), view_data.view_matrix, view_data.projection_matrix);
        for (int i = -19; i < 20; i++) {
            marking.render(shader, glm::translate(glm::mat4(1.0f), glm::vec3(0, 0.05, i * 60)), view_data.view_matrix, view_data.projection_matrix); 
        }

        glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);

        for (Entity* entity : entities) {
            if (entity) entity->drawOpaque(shader, view_data.view_matrix, view_data.projection_matrix);
        }


    // Transparent rendering
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);

        for (Entity* entity : entities) {
            if (entity) entity->drawTransparent(shader, view_data.view_matrix, view_data.projection_matrix);
        }


    // Debug
        glm::dvec3 pos = entities[target]->getPosition();
        text_renderer.render(std::format("Pos X: {:10.3f}m  Y: {:10.3f}m  Z: {:10.3f}m", pos.x, pos.y, pos.z), glm::vec2(10, 18), glm::vec4(1));

        glm::vec3 vel = entities[target]->getVelocity();
        text_renderer.render(std::format("Vel X: {:10.3f}m/s  Y: {:10.3f}m/s  Z: {:10.3f}m/s  A: {:8.1f}m/s ({:04.2f}M)", vel.x, vel.y, vel.z, glm::length(vel), glm::length(vel) / 343.0f), glm::vec2(10, 36), glm::vec4(1));

        glm::vec3 a = entities[target]->getAcceleration();
        text_renderer.render(
            std::format(
                "Acc X: {:>5.1f}G  Y: {:>5.1f}G  Z: {:>5.1f}G  A: {:>5.1f}G",
                a.x/phy::STANDARD_GRAVITY,
                a.y/phy::STANDARD_GRAVITY,
                a.z/phy::STANDARD_GRAVITY,
                glm::length(a)/phy::STANDARD_GRAVITY
            ), glm::vec2(10, 54), glm::vec4(1));

        std::span<const VirtualAxis> axes = controls.getAxes();
        text_renderer.render(
            std::format(
                "PITCH {:+6.3f}  ROLL {:+6.3f}  YAW {:+6.3f}  THROTTLE {:4.1f}",
                axes[AircraftControls::PITCH].absolute,
                axes[AircraftControls::ROLL].absolute,
                axes[AircraftControls::YAW].absolute,
                axes[AircraftControls::THROTTLE].absolute * 100.0f
            ),
            glm::vec2(10, 72), glm::vec4(1)
        );

        int y = 90;
        std::span<const PhysicPart* const> parts = entities[target]->getPhysicParts();
        for (const PhysicPart* const part : parts) {
            if (const Wing* wing = dynamic_cast<const Wing*>(part)) {
                AirfoilSample as = wing->getAirfoilSample();
                text_renderer.render(
                    std::format(
                        "{} - Alpha={:+5.1f}deg  Veff={:5.1f}m/s  Cl={:+6.3f}  Cd={:5.3f}  Cm={:+6.3f}",
                        wing->getName(), wing->getAlpha(), wing->getVeff(), as.cl, as.cd, as.cm
                    ),
                    glm::vec2(10, y), glm::vec4(1)
                );
                y += 18;
            } else if (const Engine* engine = dynamic_cast<const Engine*>(part)) {
                text_renderer.render(
                    std::format("Engine: RPM={:04.1f}%", engine->getRPM() * 100.0f),
                    glm::vec2(10, y), glm::vec4(1)
                );
                y += 18;
            }
        }


        GLenum err = glGetError();
        if (err != GL_NO_ERROR)
            std::cout << "GL error: " << err << '\n';

        SDL_GL_SwapWindow(window);
    }

    TextRenderer::terminate();

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}