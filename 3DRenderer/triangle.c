#include "display.h"
#include "triangle.h"
#include "swap.h"

///////////////////////////////////////////////////////////////////////////////
// Draw a filled a triangle with a flat bottom
///////////////////////////////////////////////////////////////////////////////
//
//        (x0,y0)
//          / \
//         /   \
//        /     \
//       /       \
//      /         \
//  (x1,y1)------(x2,y2)
//
///////////////////////////////////////////////////////////////////////////////
void fill_flat_bottom_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color) {
    // Find the two slopes (two triangle legs)
    float inv_slope_1 = (float)(x1 - x0) / (y1 - y0);
    float inv_slope_2 = (float)(x2 - x0) / (y2 - y0);

    // Start x_start and x_end from the top vertex (x0,y0)
    float x_start = x0;
    float x_end = x0;

    // Loop all the scanlines from top to bottom
    for (int y = y0; y <= y2; y++) {
        draw_line(round(x_start), y, round(x_end), y, color);
        x_start += inv_slope_1;
        x_end += inv_slope_2;
    }
}

///////////////////////////////////////////////////////////////////////////////
// Draw a filled a triangle with a flat top
///////////////////////////////////////////////////////////////////////////////
//
//  (x0,y0)------(x1,y1)
//      \         /
//       \       /
//        \     /
//         \   /
//          \ /
//        (x2,y2)
//
///////////////////////////////////////////////////////////////////////////////
void fill_flat_top_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color) {
    // Find the two slopes (two triangle legs)
    float inv_slope_1 = (float)(x0 - x2) / (y0 - y2);
    float inv_slope_2 = (float)(x1 - x2) / (y1 - y2);

    // Start x_start and x_end from the bottom vertex (x2,y2)
    float x_start = x2;
    float x_end = x2;

    // Loop all the scanlines from bottom to top
    for (int y = y2; y >= y0; y--) {
        draw_line(round(x_start), y, round(x_end), y, color);
        x_start -= inv_slope_1;
        x_end -= inv_slope_2;
    }
}

///////////////////////////////////////////////////////////////////////////////
// Draw a filled triangle with the flat-top/flat-bottom method
// We split the original triangle in two, half flat-bottom and half flat-top
///////////////////////////////////////////////////////////////////////////////
//
//          (x0,y0)
//            / \
//           /   \
//          /     \
//         /       \
//        /         \
//   (x1,y1)------(Mx,My)
//       \_           \
//          \_         \
//             \_       \
//                \_     \
//                   \    \
//                     \_  \
//                        \_\
//                           \
//                         (x2,y2)
//
///////////////////////////////////////////////////////////////////////////////
void draw_filled_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color) {
    // We need to sort the vertices by y-coordinate ascending (y0 < y1 < y2)
    if (y0 > y1) {
        int_swap(&y0, &y1);
        int_swap(&x0, &x1);
    }
    if (y1 > y2) {
        int_swap(&y1, &y2);
        int_swap(&x1, &x2);
    }
    if (y0 > y1) {
        int_swap(&y0, &y1);
        int_swap(&x0, &x1);
    }

    if (y1 == y2) {
        // Draw flat-bottom triangle
        fill_flat_bottom_triangle(x0, y0, x1, y1, x2, y2, color);
    }
    else if (y0 == y1) {
        // Draw flat-top triangle
        fill_flat_top_triangle(x0, y0, x1, y1, x2, y2, color);
    }
    else {
        // Calculate the new vertex (Mx,My) using triangle similarity
        int My = y1;
        int Mx = (((x2 - x0) * (y1 - y0)) / (y2 - y0)) + x0;

        // Draw flat-bottom triangle
        fill_flat_bottom_triangle(x0, y0, x1, y1, Mx, My, color);

        // Draw flat-top triangle
        fill_flat_top_triangle(x1, y1, Mx, My, x2, y2, color);
    }
}
///////////////////////////////////////////////////////////////////////////////
// Draw a triangle using three raw line calls
///////////////////////////////////////////////////////////////////////////////
void draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color)
{
    draw_line(x0, y0, x1, y1, color);
    draw_line(x1, y1, x2, y2, color);
    draw_line(x2, y2, x0, y0, color);

}

///////////////////////////////////////////////////////////////////////////////
// Return the barycentric weights alpha, beta, and gamma for point p
///////////////////////////////////////////////////////////////////////////////
//
//         (A)
//         /|\
//        / | \
//       /  |  \
//      /  (P)  \
//     /  /   \  \
//    / /       \ \
//   //           \\
//  (B)------------(C)
//
///////////////////////////////////////////////////////////////////////////////
vec3_t barycentric_weights(vec2_t a, vec2_t b, vec2_t c, vec2_t p) 
{
    //aim to calcutalye alpha beta gamma
    vec2_t bc = vec2_sub(c, b);
    vec2_t ba = vec2_sub(a, b);
    vec2_t bp = vec2_sub(p, b);
    vec2_t pc = vec2_sub(c, p);
    vec2_t pa = vec2_sub(a, p);


    // Compute the area of the full parallegram/triangle ABC using 2D cross product
    float area_parallelogram_abc = (bc.x * ba.y - bc.y * ba.x); // || BC x BA ||


    // alpha is the area of the small parallelogram/triangle BPC divided by the area of the full parallelogram/triangle ABC
    float alpha = (bc.x * bp.y - bc.y * bp.x) / area_parallelogram_abc;
    // Beta is the area of the small parallelogram/triangle APC divided by the area of the full parallelogram/triangle ABC
    float beta = (pc.x * pa.y - pc.y * pa.x) / area_parallelogram_abc;

    // Weight gamma is easily found since barycentric coordinates always add up to 1.0
    float gamma = 1 - alpha - beta;

    vec3_t weights = { alpha, beta, gamma };
    return weights;

}




///////////////////////////////////////////////////////////////////////////////
// Function to draw the textured pixel at position x and y using interpolation
///////////////////////////////////////////////////////////////////////////////
void draw_texel(
    int x, int y,
    uint32_t* texture,
    vec4_t point_a, vec4_t point_b, vec4_t point_c,
    tex2_t a_uv, tex2_t b_uv, tex2_t c_uv
) 
{
    vec2_t p = { .x = x, .y = y };
    vec2_t a = vec2_from_vec4(point_a);
    vec2_t b = vec2_from_vec4(point_b);
    vec2_t c = vec2_from_vec4(point_c);

    vec3_t weights = barycentric_weights(a, b, c, p);
    // alpha beta gamma might be negative becuase we use int of x and y, and some pixel might be out 
    //of the trainagle, so a b g might be negative, to fix this, we can use the % in tex_y and tex_x
    //make our tex_x and tex_y always with texture_width and texture_height
    float alpha = weights.x;
    float beta = weights.y;
    float gamma = weights.z;

    //variables to store the interpated u v reciprocal w for the current pixel
    //the reciprocal of w is to get the inverse of the original z value, which is 1/z, this is beacause
    //z is a linear operatin. Linear Interpolation is performed in Screen Space. However, due to **Perspective Projection**, 
    //the Screen Space interpolation is not linear, which causes distortion in the texture mapping.
    //but 1/z is linear, so 1/w can be interpolated linreally

    float interpolated_u;
    float interpolated_v;
    float interpolated_reciprocal_w;
    //perfrom interpaltion of u/w and v/w using barycentric weights and a factor of 1/w
    interpolated_u = (a_uv.u/point_a.w) * alpha + (b_uv.u/point_b.w) * beta + (c_uv.u/point_c.w) * gamma;
    interpolated_v = (a_uv.v / point_a.w) * alpha + (b_uv.v / point_b.w) * beta + (c_uv.v / point_c.w) * gamma;

    //also interpuaet the value of 1/w for current pixel
    interpolated_reciprocal_w = (1.0 / point_a.w) * alpha + (1.0 / point_b.w) * beta + (1.0 / point_c.w) * gamma;

    //devide back u v by 1/w
    interpolated_u /= interpolated_reciprocal_w;
    interpolated_v /= interpolated_reciprocal_w;

    //map uv coordinates to full texture weight and height
    //the reason we use % is to prevent the tex_xy outside the value of texture_width and height
    int tex_x = abs((int)(interpolated_u * texture_width)) % texture_width;
    int tex_y = abs((int)(interpolated_v * texture_height)) % texture_height;

    draw_pixel(x, y, texture[tex_y * texture_width + tex_x]);
    
        





}

///////////////////////////////////////////////////////////////////////////////
// Draw a filled triangle with the flat-top/flat-bottom method
// We split the original triangle in two, half flat-bottom and half flat-top
///////////////////////////////////////////////////////////////////////////////
//
//          (x0,y0)
//            / \
//           /   \
//          /     \
//         /       \
//        /         \
//   (x1,y1          \
//       \_           \
//          \_         \
//             \_       \
//                \_     \
//                   \    \
//                     \_  \
//                        \_\
//                           \
//                         (x2,y2)
//
///////////////////////////////////////////////////////////////////////////////
void draw_textured_triangle(
    int x0, int y0, float z0, float w0, float u0, float v0,
    int x1, int y1, float z1, float w1, float u1, float v1,
    int x2, int y2, float z2, float w2, float u2, float v2,
    uint32_t* texture
) 
{

    // We need to sort the vertices by y-coordinate ascending (y0 < y1 < y2)
    if (y0 > y1) {
        int_swap(&y0, &y1);
        int_swap(&x0, &x1);
        float_swap(&w0, &w1);
        float_swap(&z0, &z1);
        float_swap(&u0, &u1);
        float_swap(&v0, &v1);
    }
    if (y1 > y2) {
        int_swap(&y1, &y2);
        int_swap(&x1, &x2);
        float_swap(&w1, &w2);
        float_swap(&z1, &z2);
        float_swap(&u1, &u2);
        float_swap(&v1, &v2);
    }
    if (y0 > y1) {
        int_swap(&y0, &y1);
        int_swap(&x0, &x1);
        float_swap(&w0, &w1);
        float_swap(&z0, &z1);
        float_swap(&u0, &u1);
        float_swap(&v0, &v1);
    }

    //flip the v component to account for inverted uv-coords, v grow downwards
    v0 = 1.0 - v0;
    v1 = 1.0 - v1;
    v2 = 1.0 - v2;
    //create vector points and texture coordinates after sorting the vertices
    vec4_t point_a = { .x = x0, .y = y0 , .z = z0, .w = w0};
    vec4_t point_b = { .x = x1, .y = y1 , .z = z1, .w = w1 };
    vec4_t point_c = { .x = x2, .y = y2 , .z = z2, .w = w2 };
    tex2_t a_uv = { u0, v0 };
    tex2_t b_uv = { u1, v1 };
    tex2_t c_uv = { u2, v2};


    ///////////////////////////////////////////////////////
    // Render the upper part of the triangle (flat-bottom)
    ///////////////////////////////////////////////////////
    float inv_slope_1 = 0;
    float inv_slope_2 = 0;
    if ((y1 - y0) != 0) 
    {
        inv_slope_1 = (float)(x1 - x0) / (float)abs(y1 - y0);
    }
    if ((y2 - y0) != 0) 
    {
        inv_slope_2 = (float)(x2 - x0) / (float)abs(y2 - y0);
    }

    if ((y1 - y0) != 0) //y1 and y0 not in the same line
    {
        for (int y = y0; y <= y1; y++)
        {
            int x_start = x1 + (y - y1) * inv_slope_1; // ==x0 when y = y0;
            int x_end = x0 + (y - y0) * inv_slope_2; //==x0 when y = y0;
            if (x_end < x_start)
            {
                int_swap(&x_start, &x_end); //swap if x_start is to the right of x_end
            }
            for (int x = x_start; x <= x_end; x++)
            {
                draw_texel(x, y, texture, point_a, point_b, point_c, a_uv, b_uv, c_uv );

            }



        }
    
    }


    ///////////////////////////////////////////////////////
    // Render the bottom part of the triangle (flat-top)
    ///////////////////////////////////////////////////////
    inv_slope_1 = 0;
    inv_slope_2 = 0;
    if ((y2 - y1) != 0)
    {
        inv_slope_1 = (float)(x2 - x1) / (float)abs(y2 - y1);
    }
    if ((y2 - y0) != 0)
    {
        inv_slope_2 = (float)(x2 - x0) / (float)abs(y2 - y0);
    }

    if ((y2 - y1) != 0) //y2 and y1 not in the same line
    {
        for (int y = y1; y <= y2; y++)
        {
            int x_start = x1 + (y - y1) * inv_slope_1; // ==x1 when y = y1;
            int x_end = x0 + (y - y0) * inv_slope_2; //==midpoint when y = y1;
            if (x_end < x_start)
            {
                int_swap(&x_start, &x_end); //swap if x_start is to the right of x_end
            }
            for (int x = x_start; x <= x_end; x++)
            {
                draw_texel(x, y, texture, point_a, point_b, point_c, a_uv, b_uv, c_uv);

            }



        }

    }


    
    
}
