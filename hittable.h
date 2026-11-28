#ifndef HITTABLEH  
#define HITTABLEH

#include <optional>
#include "common.h"

class material;
class hittable;

struct hit_record{
        point3 p;
        vec3 normal;
        double t;
        bool front_face;
        std::shared_ptr<material> mat_ptr;
        const hittable* object = nullptr;
        void set_face_normal(const ray& r, const vec3& outward_normal) {
            bool front_face = dot(r.direction(), outward_normal) < 0;
            this->front_face = front_face;
            normal = front_face ? outward_normal : -outward_normal;
        }
};

class hittable {
    public:
        virtual ~hittable() = default;
        virtual std::optional<hit_record>  hit(const ray& r, interval ray_t) const = 0;
};


#endif