#ifndef HITTABLEH  
#define HITTABLEH

#include <optional>
#include "common.h"

// material.h zaten hittable.h'yi include ediyor; burada tekrar include edersek
// dongusel include olur. hit_record sadece pointer tuttugu icin ileri bildirim yeterli.
class material;

struct hit_record{
        point3 p;
        vec3 normal;
        double t;
        bool front_face;
        std::shared_ptr<material> mat_ptr;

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