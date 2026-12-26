#version 450

#if defined(VS)

layout(location = 0) out vec2 v_clip_pos;

const vec2 quad_corners[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main() {
    vec2 pos = quad_corners[gl_VertexIndex];
    v_clip_pos = pos;
    gl_Position = vec4(pos, 0.0, 1.0);
}

#elif defined(FS)

layout(location = 0) in vec2 v_clip_pos;
layout(location = 0) out vec4 frag_color;

layout(set = 2, binding = 0) uniform sampler3D voxels;

layout(set = 3, binding = 0) uniform Camera {
    mat4 inv_view_proj;
    mat4 view_proj;
    vec3 camera_pos;
    vec2 resolution;
};

layout(set = 3, binding = 1) uniform Clipmap {
    vec3  clipmap_size;     // In voxels
    float voxel_world_size; // In world units
};

struct Ray {
    vec3 origin;
    vec3 dir;
};

Ray GetRay() {
    Ray r;
    r.origin = camera_pos;

    vec4 p_h = inv_view_proj * vec4(v_clip_pos, 0.0, 1.0);
    vec3 p = p_h.xyz / p_h.w;

    r.dir = normalize(p - camera_pos);
    return r;
}

vec3 WorldToNDC(vec3 world_pos) {
    vec4 clip = view_proj * vec4(world_pos, 1.0);
    return clip.xyz / clip.w;
}

// Ray vs. axis-aligned box intersection (slab method). Returns (near, far).
vec2 RayAABB(vec3 ro, vec3 rd, vec3 box_min, vec3 box_max) {
    vec3 t0 = (box_min - ro) / rd;
    vec3 t1 = (box_max - ro) / rd;
    vec3 tmin = min(t0, t1);
    vec3 tmax = max(t0, t1);
    float near = max(max(tmin.x, tmin.y), tmin.z);
    float far  = min(min(tmax.x, tmax.y), tmax.z);
    return vec2(near, far);
}

void main() {
    Ray ray = GetRay();

    vec3 clipmap_world_size = clipmap_size * voxel_world_size;
    vec3 clipmap_min = floor((camera_pos - clipmap_world_size * 0.5) / voxel_world_size) * voxel_world_size;
    vec3 clipmap_max = clipmap_min + clipmap_world_size;

    vec2 t = RayAABB(ray.origin, ray.dir, clipmap_min, clipmap_max);
    if (t.x > t.y || t.y < 0.0) discard;
    t.x = max(t.x, 0.0);

    ivec3 grid_res = ivec3(clipmap_size);

    // Entry point and starting voxel
    vec3 entry = ray.origin + ray.dir * t.x;
    ivec3 voxel = ivec3(floor((entry - clipmap_min) / voxel_world_size));
    voxel = clamp(voxel, ivec3(0), grid_res - ivec3(1));

    ivec3 step = ivec3(
        (ray.dir.x >= 0.0) ? 1 : -1,
        (ray.dir.y >= 0.0) ? 1 : -1,
        (ray.dir.z >= 0.0) ? 1 : -1
    );

    // Distance to cross one voxel, and distance to the next boundary, per axis.
    // Axes where the ray direction is (near) zero get a huge value so they are never chosen.
    vec3 tDelta = vec3(1e30);
    vec3 tMax   = vec3(1e30);

    if (abs(ray.dir.x) > 1e-8) {
        tDelta.x = voxel_world_size / abs(ray.dir.x);
        float next_x = (step.x > 0) ? float(voxel.x + 1) : float(voxel.x);
        tMax.x = (clipmap_min.x + next_x * voxel_world_size - ray.origin.x) / ray.dir.x;
    }
    if (abs(ray.dir.y) > 1e-8) {
        tDelta.y = voxel_world_size / abs(ray.dir.y);
        float next_y = (step.y > 0) ? float(voxel.y + 1) : float(voxel.y);
        tMax.y = (clipmap_min.y + next_y * voxel_world_size - ray.origin.y) / ray.dir.y;
    }
    if (abs(ray.dir.z) > 1e-8) {
        tDelta.z = voxel_world_size / abs(ray.dir.z);
        float next_z = (step.z > 0) ? float(voxel.z + 1) : float(voxel.z);
        tMax.z = (clipmap_min.z + next_z * voxel_world_size - ray.origin.z) / ray.dir.z;
    }

    vec3 hit_color = vec3(0.0);
    bool hit = false;
    float t_entry = t.x; // ray-entry distance of the current voxel

    int max_steps = int(clipmap_size.x + clipmap_size.y + clipmap_size.z) + 2;

    for (int i = 0; i < max_steps; ++i) {
        if (any(lessThan(voxel, ivec3(0))) || any(greaterThanEqual(voxel, grid_res))) break;

        vec3 uvw = (vec3(voxel) + 0.5) / clipmap_size;
        vec4 voxel_data = texture(voxels, uvw);

        if (voxel_data.a > 0.5) {
            hit_color = voxel_data.rgb; // stored normal (n * 0.5 + 0.5), in [0, 1]
            hit = true;
            break;
        }

        if (tMax.x < tMax.y && tMax.x < tMax.z) {
            t_entry = tMax.x;
            voxel.x += step.x;
            tMax.x += tDelta.x;
        } else if (tMax.y < tMax.z) {
            t_entry = tMax.y;
            voxel.y += step.y;
            tMax.y += tDelta.y;
        } else {
            t_entry = tMax.z;
            voxel.z += step.z;
            tMax.z += tDelta.z;
        }
    }

    if (!hit) discard;

    vec3 hit_pos = ray.origin + ray.dir * t_entry;

    frag_color = vec4(hit_color, 0.5);
    gl_FragDepth = WorldToNDC(hit_pos).z;
}

#endif
