#include "display.h"
#include "vector.h"
#include "mesh.h"
#include "array.h"
#include "matrix.h"
#include "triangle.h"
#include "texture.h"
#include "light.h"
#include "upng.h"


bool is_running = false;

vec3_t camera_position = { .x = 0, .y = 0, .z = 0 };

mat4_t perspective_proj_matrix;
int previous_frame_time = 0;

triangle_t* triangles_to_render = NULL;


void setup(void) {

    // Initialize render mode and triangle culling method
    render_method = RENDER_WIRE;
    cull_method = CULL_BACKFACE;
    // Allocate the required memory in bytes to hold the color buffer
    color_buffer = (uint32_t*)malloc(sizeof(uint32_t) * window_width * window_height);
     
    // Creating a SDL texture that is used to display the cssolor buffer
    color_buffer_texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        window_width,
        window_height
    );

    //initialze perspective projection martix
    float fov = M_PI / 3.0; //180/3= 60 degree
    float aspect = (float)window_height / (float)window_width;
    float znear = 0.1;
    float zfar = 100.0;
    perspective_proj_matrix = mat4_make_perspective(fov, aspect, znear, zfar);

    // Loads the cube values in the mesh data structure
    //load_cube_mesh_data();
    load_obj_file_data("./assets/crab.obj");

    //load texture info from external png file
    load_png_texture_data("./assets/crab.png");
}

void process_input(void) {
    SDL_Event event;
    SDL_PollEvent(&event);

    switch (event.type) {
    case SDL_QUIT:
        is_running = false;
        break;
    case SDL_KEYDOWN:
        if (event.key.keysym.sym == SDLK_ESCAPE)
            is_running = false;
        //1234 cd
        if (event.key.keysym.sym == SDLK_1)
            render_method = RENDER_WIRE_VERTEX;
        if (event.key.keysym.sym == SDLK_2)
            render_method = RENDER_WIRE;
        if (event.key.keysym.sym == SDLK_3)
            render_method = RENDER_FILL_TRIANGLE;
        if (event.key.keysym.sym == SDLK_4)
            render_method = RENDER_FILL_TRIANGLE_WIRE;
        if (event.key.keysym.sym == SDLK_5)
            render_method = RENDER_TEXTURED;
        if (event.key.keysym.sym == SDLK_6)
            render_method = RENDER_TEXTURED_WIRE;

        if (event.key.keysym.sym == SDLK_c)
            cull_method = CULL_BACKFACE;
        if (event.key.keysym.sym == SDLK_d)
            cull_method = CULL_NONE;
        break;
    }
}

/*vec2_t orthographic_project(vec3_t point)
{
    vec2_t projected_point = { .x = fov_factor * point.x, .y = fov_factor * point.y };
    return projected_point;

}
 
vec2_t perspective_project(vec3_t point)
{
    vec2_t projected_point = { .x = (fov_factor * point.x) / point.z, .y = (fov_factor * point.y) / point.z };
    return projected_point;

}*/

void update(void) {

    // Wait some time until the reach the target frame time in milliseconds
    int time_to_wait = FRAME_TARGET_TIME - (SDL_GetTicks() - previous_frame_time);
    // Only delay execution if we are running too fast
    if (time_to_wait > 0 && time_to_wait <= FRAME_TARGET_TIME) {
        SDL_Delay(time_to_wait);
    }

    previous_frame_time = SDL_GetTicks();
    triangles_to_render = NULL;



    //apply scale / tranlation, rotation onthe animation frame by frame 
    mesh.rotation.x += 0.01;
    mesh.rotation.y += 0.01;
    mesh.rotation.z += 0.01;



    //mesh.scale.x += 0.002;
    //mesh.scale.y += 0.001;

    //mesh.translation.x += 0.01;
    mesh.translation.z = 5.0;

    //use world marix to scale translate and rotation  vector

    mat4_t scale_matrix = mat4_make_scale(mesh.scale.x, mesh.scale.y, mesh.scale.z);
    mat4_t translate_matrix = mat4_make_translate(mesh.translation.x, mesh.translation.y, mesh.translation.z);
    mat4_t rotate_matrix_x = mat4_make_rotate_x(mesh.rotation.x);
    mat4_t rotate_matrix_y = mat4_make_rotate_y(mesh.rotation.y);
    mat4_t rotate_matrix_z = mat4_make_rotate_z(mesh.rotation.z);

    // Loop all triangle faces of our mesh
    int num_faces = array_length(mesh.faces);

    for (int i = 0; i < num_faces; i++) {
        face_t mesh_face = mesh.faces[i];

        vec3_t face_vertices[3];
        face_vertices[0] = mesh.vertices[mesh_face.a];
        face_vertices[1] = mesh.vertices[mesh_face.b];
        face_vertices[2] = mesh.vertices[mesh_face.c];

       

        vec4_t transformed_vertices[3];

        // Loop all three vertices of this current face and apply transformations
        for (int j = 0; j < 3; j++) {
            vec4_t transformed_vertex = vec4_from_vec3(face_vertices[j]);
            //multiply the vertex by (((scale matrix,rotate matrix, amd  translate matrix)) world matrix
            // order matters!!!

            mat4_t world_matrix = mat4_identity();
            world_matrix = mat4_mul_mat4(scale_matrix, world_matrix);
            world_matrix = mat4_mul_mat4(rotate_matrix_z, world_matrix);
            world_matrix = mat4_mul_mat4(rotate_matrix_y, world_matrix);
            world_matrix = mat4_mul_mat4(rotate_matrix_x, world_matrix);
            world_matrix = mat4_mul_mat4(translate_matrix, world_matrix);

            transformed_vertex = mat4_mul_vec4(world_matrix, transformed_vertex);
            
            transformed_vertices[j] = transformed_vertex;

            
        }
        
        // Backface culling test to see if the current face should be projected
        
        
        
        //chck backfac3 culling
        vec3_t vector_a = vec3_from_vec4(transformed_vertices[0]); /*   A   */
        vec3_t vector_b = vec3_from_vec4(transformed_vertices[1]); /*  / \  */
        vec3_t vector_c = vec3_from_vec4(transformed_vertices[2]); /* C---B */
        //get ac and ab
        vec3_t vector_ab = vec3_sub(vector_b, vector_a);
        vec3_t vector_ac = vec3_sub(vector_c, vector_a);
        //normalize
        vec3_normalize(&vector_ab);
        vec3_normalize(&vector_ac);
        //get cross product to get face normal
        vec3_t normal = vec3_cross(vector_ab, vector_ac);
        vec3_normalize(&normal);
       

        if (cull_method == CULL_BACKFACE) 
        {
            //get vector from a to camera pos
            vec3_t camera_ray = vec3_sub(camera_position, vector_a);
            //get dot product from the camera to the normall to check the similairy
            float dot_normal_camera = vec3_dot(camera_ray, normal);

            if (dot_normal_camera < 0)
            {
                continue;
            }
        }
            
       
        
        
        //calculate the average depth for the triangle to ensure the render order for each triangle

        float avg_depth = (transformed_vertices[0].z + transformed_vertices[1].z + transformed_vertices[2].z) / 3.0;



        //to get the projected triangles
        vec4_t projected_points[3];
        for (int j = 0; j < 3; j++) {


            // Project the current vertex
            projected_points[j] = mat4_mul_vec4_perspective_project(perspective_proj_matrix, transformed_vertices[j]);
            

            //scqle into the view
            projected_points[j].x *= (window_width / 2.0);
            projected_points[j].y *= (window_height / 2.0);

            //invert the y values to account for flipped screen y coordinate
            projected_points[j].y *= -1;

            //translate the projected points to the middle of the screen
            projected_points[j].x += (window_width / 2.0);
            projected_points[j].y += (window_height / 2.0);



        }
        //calcute the shade intensity based on how aligned is the face normal and the inverse of light direction
        float light_intensity_factor = -vec3_dot(normal, light.direction);
        //calcute the triangle color based on the light angle
        uint32_t triangle_color = light_apply_intensity(mesh_face.color, light_intensity_factor);


        triangle_t projected_triangle =
        {
            .points = { {projected_points[0].x, projected_points[0].y, projected_points[0].z, projected_points[0].w},
                        {projected_points[1].x, projected_points[1].y, projected_points[1].z, projected_points[1].w},
                        {projected_points[2].x, projected_points[2].y, projected_points[2].z, projected_points[2].w},
                      },
            .texcoords = {  {mesh_face.a_uv.u, mesh_face.a_uv.v},
                            {mesh_face.b_uv.u, mesh_face.b_uv.v},
                            {mesh_face.c_uv.u, mesh_face.c_uv.v}
                         },
            .color = triangle_color,
            .avg_depth = avg_depth
        
        };
        // Save the projected triangle in the array of triangles to render
        array_push(triangles_to_render, projected_triangle);
    }

    //sort the triangle to render by their avg_depth
    int num_triangles = array_length(triangles_to_render);
    for (int i = 0; i < num_triangles; i++) 
    {
        for(int j = i; j < num_triangles; j++)
        {
            if (triangles_to_render[i].avg_depth < triangles_to_render[j].avg_depth) 
            {
                triangle_t temp = triangles_to_render[i];
                triangles_to_render[i] = triangles_to_render[j];
                triangles_to_render[j] = temp;
            }
            
        
        }
    
    }
}

void render(void) {


    clear_color_buffer(0xFF000000);
    draw_grid();

    int num_triangles = array_length(triangles_to_render);
    for (int i = 0; i < num_triangles; i++)
    {
        triangle_t triangle = triangles_to_render[i];
        // Draw filled triangle
        if (render_method == RENDER_FILL_TRIANGLE || render_method == RENDER_FILL_TRIANGLE_WIRE) {
            draw_filled_triangle(
                triangle.points[0].x, triangle.points[0].y, // vertex A
                triangle.points[1].x, triangle.points[1].y, // vertex B
                triangle.points[2].x, triangle.points[2].y, // vertex C
                triangle.color
            );
        }

        //Draw textured triangle
        if (render_method == RENDER_TEXTURED || render_method == RENDER_TEXTURED_WIRE) 
        {
            draw_textured_triangle(
                triangle.points[0].x, triangle.points[0].y, triangle.points[0].z, triangle.points[0].w, triangle.texcoords[0].u, triangle.texcoords[0].v,// vertex A
                triangle.points[1].x, triangle.points[1].y, triangle.points[1].z, triangle.points[1].w, triangle.texcoords[1].u, triangle.texcoords[1].v,// vertex B
                triangle.points[2].x, triangle.points[2].y, triangle.points[2].z, triangle.points[2].w, triangle.texcoords[2].u, triangle.texcoords[2].v, // vertex C
                mesh_texture
            );

        
        
        }

        // Draw triangle wireframe
        if (render_method == RENDER_WIRE || render_method == RENDER_WIRE_VERTEX || render_method == RENDER_FILL_TRIANGLE_WIRE || render_method == RENDER_TEXTURED_WIRE) {
            draw_triangle(
                triangle.points[0].x, triangle.points[0].y, // vertex A
                triangle.points[1].x, triangle.points[1].y, // vertex B
                triangle.points[2].x, triangle.points[2].y, // vertex C
                0xFFFFFFFF
            );
        }

        // Draw triangle vertex points
        if (render_method == RENDER_WIRE_VERTEX) {
            draw_rect(triangle.points[0].x - 3, triangle.points[0].y - 3, 6, 6, 0xFF0000FF); // vertex A
            draw_rect(triangle.points[1].x - 3, triangle.points[1].y - 3, 6, 6, 0xFF0000FF); // vertex B
            draw_rect(triangle.points[2].x - 3, triangle.points[2].y - 3, 6, 6, 0xFF0000FF); // vertex C
        }

    }

    // Clear the array of triangles to render every frame loop
    array_free(triangles_to_render);


    render_color_buffer();


    SDL_RenderPresent(renderer);
}

void free_resources(void) {
    free(color_buffer);
    upng_free(png_texture);
    array_free(mesh.faces);
    array_free(mesh.vertices);
}

int main(void) {
    is_running = initialize_window();

    setup();

    while (is_running) {
        process_input();
        update();
        render();
    }

    destroy_window();
    free_resources();

    return 0;
}
