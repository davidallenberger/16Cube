#pragma once
#include "CubeCore.h"
#include "TextureEngine.h"

enum SplitWaveMode2026 {
    SPLIT_2026_MIRRORED_Z,
    SPLIT_2026_OPPOSING_X,
    SPLIT_2026_OPPOSING_Y,
    SPLIT_2026_RANDOM
};
enum RenderMode {
    RENDER_SOLID,
    RENDER_SHELL,
    RENDER_WIREFRAME
};

enum WaveShape {
    WAVE_RADIAL,     // Drops like a pebble
    WAVE_DIRECTIONAL // Rolls like an ocean wave
};

namespace GeometryEngine {

    static inline int16_t max4(int16_t a, int16_t b, int16_t c, int16_t d) {
        int16_t m = a;
        if (b > m) m = b;
        if (c > m) m = c;
        if (d > m) m = d;
        return m;
    }

   inline uint8_t getCoverage(int d_surface, int d_edge, RenderMode mode, int blur = 2) {
        if (mode == RENDER_SOLID) {
            if (d_surface <= -blur) return 255; 
            if (d_surface >= blur) return 0; 
            return 255 - ((d_surface + blur) * 255 / (blur * 2));
        }
        else if (mode == RENDER_SHELL) {
            int abs_d = abs(d_surface);
            if (abs_d >= blur) return 0;
            return 255 - (abs_d * 255 / blur);
        }
        else if (mode == RENDER_WIREFRAME) {
            // FIX: Ensure we are actually on the outer shell, not deep inside
            int abs_surf = abs(d_surface);
            if (abs_surf >= blur) return 0; 
            
            int abs_edge = abs(d_edge);
            if (abs_edge >= blur) return 0; 

            uint8_t edge_cov = 255 - (abs_edge * 255 / blur);
            uint8_t surf_cov = 255 - (abs_surf * 255 / blur);
            
            // Fade the wireframe line gracefully in all directions
            return (edge_cov < surf_cov) ? edge_cov : surf_cov;
        }
        return 0;
    }

    inline void drawFastLine3D(int x0, int y0, int z0, int x1, int y1, int z1, const TextureState &tex) {
        int dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        int steps = max(abs(dx), max(abs(dy), abs(dz)));

        if (steps == 0) {
            if (x0 >= 0 && x0 < RNDR_X && y0 >= 0 && y0 < RNDR_Y && z0 >= 0 && z0 < RNDR_Z) {
                setVoxel(x0, y0, z0, tex.getColor(x0, y0, z0));
            }
            return;
        }

        float fx = (float)x0, fy = (float)y0, fz = (float)z0;
        float sx = (float)dx / steps, sy = (float)dy / steps, sz = (float)dz / steps;

        for (int i = 0; i <= steps; i++) {
            int xi = (int)lroundf(fx), yi = (int)lroundf(fy), zi = (int)lroundf(fz);
            if (xi >= 0 && xi < RNDR_X && yi >= 0 && yi < RNDR_Y && zi >= 0 && zi < RNDR_Z) {
                setVoxel(xi, yi, zi, tex.getColor(xi, yi, zi));
            }
            fx += sx; fy += sy; fz += sz;
        }
    }

    // Blend along a strand while keeping its horizontal address fixed.
    inline void drawStrandVoxel(int x, int y, float z, CRGB color) {
        if (x < 0 || x >= RNDR_X || y < 0 || y >= RNDR_Y || z <= -1.0f || z >= RNDR_Z) return;
        const int lower = int(floorf(z));
        const uint8_t upperWeight = uint8_t((z - lower) * 255.0f);
        if (lower >= 0) {
            CRGB bottom = color;
            bottom.nscale8(255 - upperWeight);
            setVoxel(x, y, lower, getVoxel(x, y, lower) + bottom);
        }
        if (upperWeight > 0 && lower + 1 < RNDR_Z) {
            color.nscale8(upperWeight);
            setVoxel(x, y, lower + 1, getVoxel(x, y, lower + 1) + color);
        }
    }

    // ==========================================
    // 3D WU VOXEL (Sub-Voxel Anti-Aliasing)
    // ==========================================
    inline void drawWuVoxel(int32_t x_fp, int32_t y_fp, int32_t z_fp, CRGB col, bool preserveColor = false) {
        int ix = x_fp >> 8;
        int iy = y_fp >> 8;
        int iz = z_fp >> 8;
        
        uint8_t fx = x_fp & 0xFF;
        uint8_t fy = y_fp & 0xFF;
        uint8_t fz = z_fp & 0xFF;
        
        uint8_t ifx = 255 - fx;
        uint8_t ify = 255 - fy;
        uint8_t ifz = 255 - fz;

        uint8_t w000 = ((uint32_t)ifx * ify * ifz) >> 16;
        uint8_t w100 = ((uint32_t)fx  * ify * ifz) >> 16;
        uint8_t w010 = ((uint32_t)ifx * fy  * ifz) >> 16;
        uint8_t w110 = ((uint32_t)fx  * fy  * ifz) >> 16;
        uint8_t w001 = ((uint32_t)ifx * ify * fz ) >> 16;
        uint8_t w101 = ((uint32_t)fx  * ify * fz ) >> 16;
        uint8_t w011 = ((uint32_t)ifx * fy  * fz ) >> 16;
        uint8_t w111 = ((uint32_t)fx  * fy  * fz ) >> 16;

        auto plot = [preserveColor](int x, int y, int z, CRGB c, uint8_t w) {
            if (w > 0 && x >= 0 && x < RNDR_X && y >= 0 && y < RNDR_Y && z >= 0 && z < RNDR_Z) {
                CRGB drawn = c;
                drawn.nscale8(w);
                CRGB existing = getVoxel(x, y, z);
                if (!preserveColor) setVoxel(x, y, z, existing + drawn);
                else if (max(drawn.r,max(drawn.g,drawn.b)) > max(existing.r,max(existing.g,existing.b)))
                    setVoxel(x,y,z,drawn);
            }
        };

        plot(ix,   iy,   iz,   col, w000);
        plot(ix+1, iy,   iz,   col, w100);
        plot(ix,   iy+1, iz,   col, w010);
        plot(ix+1, iy+1, iz,   col, w110);
        plot(ix,   iy,   iz+1, col, w001);
        plot(ix+1, iy,   iz+1, col, w101);
        plot(ix,   iy+1, iz+1, col, w011);
        plot(ix+1, iy+1, iz+1, col, w111);
    }

    struct Point3 { float x, y, z; };

    // Additive distance queries for procedural fields. Unit, orthogonal u/v
    // vectors define the ring plane; no LED writes or material policy here.
    inline float torusDistance(Point3 p,Point3 center,Point3 u,Point3 v,float radius,float tubeRadius) {
        const float x=p.x-center.x,y=p.y-center.y,z=p.z-center.z;
        const float a=x*u.x+y*u.y+z*u.z,b=x*v.x+y*v.y+z*v.z;
        const Point3 n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        const float height=x*n.x+y*n.y+z*n.z;
        const float radial=sqrtf(a*a+b*b)-radius;
        return sqrtf(radial*radial+height*height)-tubeRadius;
    }

    // Finite undulating sheet, with gradient-corrected normal distance so
    // crest slopes do not change its apparent thickness. Inputs use voxels.
    inline float wavePatchDistance(Point3 p,Point3 center,Point3 u,Point3 v,
                                   float halfU,float halfV,float amplitude,float phase,float thickness) {
        const float x=p.x-center.x,y=p.y-center.y,z=p.z-center.z;
        const float a=x*u.x+y*u.y+z*u.z,b=x*v.x+y*v.y+z*v.z;
        const Point3 n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        const float c=x*n.x+y*n.y+z*n.z;
        const float first=.34f*a+phase,second=.27f*b-.7f*phase;
        const float height=amplitude*(.65f*sinf(first)+.35f*sinf(second));
        const float da=amplitude*.65f*.34f*cosf(first),db=amplitude*.35f*.27f*cosf(second);
        const float normal=max(0.0f,fabsf(c-height)/sqrtf(1+da*da+db*db)-thickness);
        const float edgeU=max(0.0f,fabsf(a)-halfU),edgeV=max(0.0f,fabsf(b)-halfV);
        return sqrtf(normal*normal+edgeU*edgeU+edgeV*edgeV);
    }


    // Explicit one-voxel point for crisp grid-aligned paths. Round once, with
    // no fractional halo; retain a whole hue when samples share the voxel.
    inline void drawCrispVoxel(Point3 p, CRGB color) {
        const int x=lroundf(p.x),y=lroundf(p.y),z=lroundf(p.z);
        if (x<0 || x>=RNDR_X || y<0 || y>=RNDR_Y || z<0 || z>=RNDR_Z) return;
        const CRGB existing=getVoxel(x,y,z);
        if (max(color.r,max(color.g,color.b)) > max(existing.r,max(existing.g,existing.b)))
            setVoxel(x,y,z,color);
    }

    // A cross section of a helix at the caller's phase and axial offset.
    inline Point3 helixPoint(Point3 center, float radius, float phase, float axialOffset) {
        return {center.x + cosf(phase) * radius, center.y + sinf(phase) * radius,
                center.z + axialOffset};
    }

    // Shared shape tumble in degrees. The caller supplies its own phase and speed.
    inline Point3 tumbleAngles(float phase, float speed) {
        return {phase * (0.5f * speed), phase * (0.8f * speed), phase * (0.3f * speed)};
    }

    struct TumbleRotation {
        float cx, sx, cy, sy, cz, sz;

        explicit TumbleRotation(Point3 angles) {
            const float x = fmodf(angles.x, 360.0f) * (PI / 180.0f);
            const float y = fmodf(angles.y, 360.0f) * (PI / 180.0f);
            const float z = fmodf(angles.z, 360.0f) * (PI / 180.0f);
            cx = cosf(x); sx = sinf(x);
            cy = cosf(y); sy = sinf(y);
            cz = cosf(z); sz = sinf(z);
        }

        Point3 apply(Point3 p) const {
            const float yy = cx * p.y - sx * p.z;
            const float zz = sx * p.y + cx * p.z;
            const float xx = cy * p.x + sy * zz;
            return {cz * xx - sz * yy, sz * xx + cz * yy, -sy * p.x + cy * zz};
        }
    };

    struct FractalSample {
        float distance; // Finite-iteration distance estimate; negative is inside.
        float orbitTrap; // Material contour: closest orbit radius or recursive scale.
    };

    // One solid paint-like body. Invertible twists stir its material regions;
    // strong shears pull/fold its silhouette. Smooth coordinate compression
    // keeps extrusions near the cube faces rather than shrinking the whole body.
    struct StirredMaterialField {
        static constexpr float Radius=.95f,Compact=1.65f;
        float a,b,c,d,pa,pb,pc,pd,twistA,twistB,phaseA,phaseB,extent;
        Point3 u,v,w;
        struct Material {Point3 point,dx,dy,dz;};
        static Point3 add(Point3 a,Point3 b,float t=1){return {a.x+t*b.x,a.y+t*b.y,a.z+t*b.z};}
        static Point3 mul(Point3 p,float t){return {p.x*t,p.y*t,p.z*t};}
        StirredMaterialField(float seconds,float halfExtent) {
            const float t=seconds*2.7f;
            const float ramp=constrain(seconds/1.6f,0.f,1.f),power=ramp*ramp*(3-2*ramp);
            a=power*(.75f+.32f*sinf(t*.83f));b=power*.50f*cosf(t*.71f);
            c=power*(.67f+.28f*sinf(t*.67f+1));d=power*.64f*cosf(t*.79f);
            pa=t*1.13f;pb=-t*.97f;pc=t*.89f;pd=-t*1.07f;
            twistA=power*(2.8f+1.1f*sinf(t*.41f));twistB=power*(2.5f+.9f*cosf(t*.37f));
            phaseA=t*.61f;phaseB=-t*.53f;
            const float bound=Radius+fabsf(a)+fabsf(b)+fabsf(c)+fabsf(d);
            const float reach=Compact*bound;
            extent=(halfExtent-.35f)*sqrtf(1+reach*reach)/reach;
            const TumbleRotation rotation({25+seconds*9,15+seconds*13,seconds*7});
            u=rotation.apply({1,0,0});v=rotation.apply({0,1,0});w=rotation.apply({0,0,1});
        }
        Material transport(Point3 p) const {
            // Invert the bounded coordinate compression and carry its Jacobian.
            const float px=constrain(p.x/extent,-.99999f,.99999f),py=constrain(p.y/extent,-.99999f,.99999f),pz=constrain(p.z/extent,-.99999f,.99999f);
            const float ix=1/sqrtf(1-px*px),iy=1/sqrtf(1-py*py),iz=1/sqrtf(1-pz*pz);
            const Point3 s{px*ix/Compact,py*iy/Compact,pz*iz/Compact};
            float x=s.x*u.x+s.y*u.y+s.z*u.z,y=s.x*v.x+s.y*v.y+s.z*v.z,z=s.x*w.x+s.y*w.y+s.z*w.z;
            const Point3 stretch{ix*ix*ix/(extent*Compact),iy*iy*iy/(extent*Compact),iz*iz*iz/(extent*Compact)};
            Point3 jx{u.x*stretch.x,u.y*stretch.y,u.z*stretch.z},jy{v.x*stretch.x,v.y*stretch.y,v.z*stretch.z},jz{w.x*stretch.x,w.y*stretch.y,w.z*stretch.z};
            jy=add(jy,jx,-2.5f*d*cosf(2.5f*x+pd));y-=d*sinf(2.5f*x+pd);
            jx=add(jx,jz,-2.5f*c*cosf(2.5f*z+pc));x-=c*sinf(2.5f*z+pc);
            jz=add(add(jz,jx,-2*a*cosf(2*x+pa)),jy,-2*b*cosf(2*y+pb));z-=a*sinf(2*x+pa)+b*sinf(2*y+pb);
            const float angleB=twistB*sinf(1.8f*x+phaseB),cb=cosf(angleB),sb=sinf(angleB),db=1.8f*twistB*cosf(1.8f*x+phaseB);
            const float yy=cb*y+sb*z,zz=-sb*y+cb*z;
            const Point3 jyy=add(add(mul(jy,cb),jz,sb),jx,zz*db),jzz=add(add(mul(jy,-sb),jz,cb),jx,-yy*db);
            const float angleA=twistA*sinf(1.8f*zz+phaseA),ca=cosf(angleA),sa=sinf(angleA),da=1.8f*twistA*cosf(1.8f*zz+phaseA);
            const float qx=ca*x+sa*yy,qy=-sa*x+ca*yy;
            return {{qx,qy,zz},add(add(mul(jx,ca),jyy,sa),jzz,qy*da),add(add(mul(jx,-sa),jyy,ca),jzz,-qx*da),jzz};
        }
        Point3 materialPoint(Point3 p) const {
            const float px=constrain(p.x/extent,-.99999f,.99999f),py=constrain(p.y/extent,-.99999f,.99999f),pz=constrain(p.z/extent,-.99999f,.99999f);
            const Point3 s{px/(sqrtf(1-px*px)*Compact),py/(sqrtf(1-py*py)*Compact),pz/(sqrtf(1-pz*pz)*Compact)};
            float x=s.x*u.x+s.y*u.y+s.z*u.z,y=s.x*v.x+s.y*v.y+s.z*v.z,z=s.x*w.x+s.y*w.y+s.z*w.z;
            y-=d*sinf(2.5f*x+pd);x-=c*sinf(2.5f*z+pc);z-=a*sinf(2*x+pa)+b*sinf(2*y+pb);
            const float angleB=twistB*sinf(1.8f*x+phaseB),cb=cosf(angleB),sb=sinf(angleB),yy=cb*y+sb*z,zz=-sb*y+cb*z;
            const float angleA=twistA*sinf(1.8f*zz+phaseA),ca=cosf(angleA),sa=sinf(angleA);
            return {ca*x+sa*yy,-sa*x+ca*yy,zz};
        }
        Point3 worldPoint(Point3 q) const {
            const float aa=twistA*sinf(1.8f*q.z+phaseA),ca=cosf(aa),sa=sinf(aa);
            const float xx=ca*q.x-sa*q.y,yy=sa*q.x+ca*q.y;
            const float bb=twistB*sinf(1.8f*xx+phaseB),cb=cosf(bb),sb=sinf(bb);
            const float y0=cb*yy-sb*q.z,z0=sb*yy+cb*q.z;
            const float z=z0+a*sinf(2*xx+pa)+b*sinf(2*y0+pb),x=xx+c*sinf(2.5f*z+pc),y=y0+d*sinf(2.5f*x+pd);
            Point3 s{Compact*(x*u.x+y*v.x+z*w.x),Compact*(x*u.y+y*v.y+z*w.y),Compact*(x*u.z+y*v.z+z*w.z)};
            return {extent*s.x/sqrtf(1+s.x*s.x),extent*s.y/sqrtf(1+s.y*s.y),extent*s.z/sqrtf(1+s.z*s.z)};
        }
        static float materialHue(Point3 q) {
            // Eight equal original octants; narrow smooth joins are carried
            // with the material too. No hue scrolling or world-space recolor.
            const auto side=[](float v){float t=constrain(.5f+v/.10f,0.f,1.f);return t*t*(3-2*t);};
            return 32*(side(q.x)+2*side(q.y)+4*side(q.z));
        }
        FractalSample operator()(Point3 p) const {
            if(max(fabsf(p.x),max(fabsf(p.y),fabsf(p.z)))>=extent)return {2,0};
            const Material m=transport(p);const Point3 q=m.point;
            const float radius=sqrtf(q.x*q.x+q.y*q.y+q.z*q.z);
            if(radius>Radius+.35f)return {2,materialHue(q)};
            const float inv=1/max(.00001f,radius);
            const Point3 gradient=mul(add(add(mul(m.dx,q.x),m.dy,q.y),m.dz,q.z),inv);
            const float norm=max(.0001f,sqrtf(gradient.x*gradient.x+gradient.y*gradient.y+gradient.z*gradient.z));
            return {(radius-Radius)/norm,materialHue(q)};
        }
    };

    // Large, fixed-axis solids for the Shape Morph audition. The hourglass
    // taper and opposed hemisphere orientation follow the existing primitives.
    struct ShapeMorphField {
        static constexpr unsigned ShapeCount=5;
        unsigned from,to;
        float blend,scale;
        ShapeMorphField(unsigned from,unsigned to,float blend,float scale=1.f)
            :from(from),to(to),blend(blend),scale(scale) {}
        static float keyframe(Point3 p,unsigned key) {
            const float ax=fabsf(p.x),ay=fabsf(p.y),az=fabsf(p.z);
            const float box=max(ax,max(ay,az))-1.f;
            const float octa=(ax+ay+az-1.f)*.577350269f;
            switch(key%ShapeCount) {
                case 0:return box; // Maximum cube / regular hexahedron.
                case 1:return max(box,(ax+ay+az-2.05f)*.577350269f);
                case 2:return octa;
                case 3: {
                    const float target=.7f*az+.3f*sqrtf(az);
                    return max(sqrtf(p.x*p.x+p.y*p.y)-target,az-1.f);
                }
                default: {
                    // Sphere centers at the top/bottom caps, pointed inward.
                    const float dz=az-1.f;
                    return max(sqrtf(p.x*p.x+p.y*p.y+dz*dz)-1.f,az-1.f);
                }
            }
        }
        FractalSample operator()(Point3 p) const {
            if(scale<=0.f)return {1.f,0}; // Truly empty startup, no AA glow.
            p={p.x/scale,p.y/scale,p.z/scale};
            const float a=keyframe(p,from),b=keyframe(p,to);
            return {(a+(b-a)*blend)*scale,0};
        }
    };

    // Tom Lowe's Mandelbox construction: box fold, sphere fold, then scale
    // and add the original point. Four folds intentionally retain features
    // large enough for a 16-voxel axis. This is a distance-field sample, not
    // a camera-dependent ray march; any face sees the same physical volume.
    inline FractalSample mandelboxField(Point3 point, float scale = 2.8f) {
        Point3 p = point;
        float derivative = 1.0f;
        float trap = 100.0f;
        for (unsigned iteration = 0; iteration < 4; ++iteration) {
            p.x = 2.0f * constrain(p.x, -1.0f, 1.0f) - p.x;
            p.y = 2.0f * constrain(p.y, -1.0f, 1.0f) - p.y;
            p.z = 2.0f * constrain(p.z, -1.0f, 1.0f) - p.z;
            const float radiusSq = p.x*p.x + p.y*p.y + p.z*p.z;
            trap = min(trap, radiusSq);
            const float fold = radiusSq < 0.25f ? 4.0f :
                               (radiusSq < 1.0f ? 1.0f / radiusSq : 1.0f);
            p = {p.x * fold * scale + point.x,
                 p.y * fold * scale + point.y,
                 p.z * fold * scale + point.z};
            derivative = derivative * fold * fabsf(scale) + 1.0f;
        }
        const float radius = sqrtf(p.x*p.x + p.y*p.y + p.z*p.z);
        const float absoluteScale = fabsf(scale);
        const float finiteCorrection = 1.0f / (absoluteScale * absoluteScale * absoluteScale);
        return {(radius - fabsf(scale - 1.0f)) / derivative - finiteCorrection,
                sqrtf(trap)};
    }

    // White/Nylander power-eight Mandelbulb. Three angle doublings evaluate
    // sin/cos(8 theta/phi) algebraically: no per-iteration atan/acos/pow/trig.
    // Only resolved coarse lobes are requested; deeper iterations at this
    // resolution mostly add flicker and CPU cost.
    inline FractalSample mandelbulbField(Point3 point) {
        Point3 p = point;
        float derivative = 1.0f;
        float trap = 100.0f;
        for (unsigned iteration = 0; iteration < 5; ++iteration) {
            const float radiusSq = p.x*p.x + p.y*p.y + p.z*p.z;
            const float radius = sqrtf(radiusSq);
            if (radiusSq > 4.0f) {
                return {0.5f * logf(radius) * radius / derivative, sqrtf(trap)};
            }
            trap = min(trap, radiusSq);
            const float horizontal = sqrtf(p.x*p.x + p.y*p.y);
            float st = radius > 0.000001f ? horizontal / radius : 0.0f;
            float ct = radius > 0.000001f ? p.z / radius : 1.0f;
            float sp = horizontal > 0.000001f ? p.y / horizontal : 0.0f;
            float cp = horizontal > 0.000001f ? p.x / horizontal : 1.0f;
            for (unsigned doubling = 0; doubling < 3; ++doubling) {
                const float nextSt = 2.0f * st * ct;
                ct = ct*ct - st*st;
                st = nextSt;
                const float nextSp = 2.0f * sp * cp;
                cp = cp*cp - sp*sp;
                sp = nextSp;
            }
            const float radius4 = radiusSq * radiusSq;
            const float radius8 = radius4 * radius4;
            derivative = (radius > 0.000001f ? 8.0f * radius8 / radius : 0.0f) * derivative + 1.0f;
            p = {radius8 * st * cp + point.x,
                 radius8 * st * sp + point.y,
                 radius8 * ct + point.z};
        }
        const float radiusSq = p.x*p.x + p.y*p.y + p.z*p.z;
        if (radiusSq > 4.0f) {
            const float radius = sqrtf(radiusSq);
            return {0.5f * logf(radius) * radius / derivative, sqrtf(trap)};
        }
        return {-1.0f, sqrtf(trap)};
    }

    // Coarse recursive architecture with a continuous scale conveyor. Each
    // large frame contains smaller corner copies, not just another
    // concentric outline. Cache scale/visibility once per frame. New tiny
    // generations enter below visibility and oversized generations fade out
    // before the scale index wraps, so the cycle has no geometric reset.
    struct RecursiveScaffoldField {
        float unitsPerVoxel;
        float radius[5], coordinate[5];

        RecursiveScaffoldField(float cycle, float units)
            : unitsPerVoxel(units) {
            for (int layer = 0; layer < 5; ++layer) {
                coordinate[layer] = cycle + layer - 3;
                radius[layer] = powf(3.0f, coordinate[layer]);
            }
        }

        static float cubeEdgeDistance(Point3 p, float r) {
            const float x = fabsf(p.x) - r, y = fabsf(p.y) - r, z = fabsf(p.z) - r;
            const float xx = x*x, yy = y*y, zz = z*z;
            const float ax = max(0.0f, x), ay = max(0.0f, y), az = max(0.0f, z);
            return sqrtf(min(ax*ax + yy + zz, min(xx + ay*ay + zz, xx + yy + az*az)));
        }


        FractalSample operator()(Point3 point) const {
            FractalSample closest{100.0f, 0.0f};
            const float feather = 0.65f * unitsPerVoxel;
            for (unsigned layer = 0; layer < 5; ++layer) {
                // A fixed endpoint fade is also what makes scale wrap seamless.
                const float outerFade = constrain((3.0f - radius[layer]) / 1.0f, 0.0f, 1.0f);
                if (outerFade <= 0.0f) continue;
                float r = radius[layer];
                Point3 p = point;
                for (unsigned depth = 0; depth < 3u; ++depth) {
                    const float visibility = outerFade * constrain(r / unitsPerVoxel - 1.0f, 0.0f, 1.0f);
                    if (visibility <= 0.0f) break;
                    const float edge = cubeEdgeDistance(p, r);
                    const float distance = max(0.0f, edge - 0.28f * unitsPerVoxel) +
                                           (1.0f - visibility) * feather;
                    if (distance < closest.distance) {
                        closest = {distance, (coordinate[layer] - depth) * 0.36f};
                    }
                    // Eight one-third-scale children at the cube corners.
                    const float shift = r * (2.0f / 3.0f);
                    p = {fabsf(p.x) - shift, fabsf(p.y) - shift, fabsf(p.z) - shift};
                    r /= 3.0f;
                }
            }
            return closest;
        }
    };

    // Closed edge walk over a cube, its eight corner children and center copy.
    // The center connects at the inner vertex of the first corner child, just
    // as in the visible initial RecursiveScaffoldField. Each edge
    // is visited; four edges are retraced to close the walk without jumping.
    // Arclength is measured in canvas voxels, so rectangular canvases and
    // differently sized generations all retain the same travel speed.
    struct RecursiveCubePath {
        // Keep descending while a child rectangle still spans one voxel.
        static unsigned levelsForSpan(Point3 span) {
            float size=min(span.x,min(span.y,span.z));
            unsigned levels=1;
            while(size/3>=1 && levels<5) { size/=3;++levels; }
            return levels;
        }
        static float length(Point3 span,unsigned levels=0) {
            return rawLength(span,levels ? levels : levelsForSpan(span));
        }
        static Point3 point(float distance,Point3 span,unsigned levels=0) {
            levels=levels ? levels : levelsForSpan(span);
            const float total=rawLength(span,levels);
            if(total<=0) return {0,0,0};
            distance=fmodf(distance,total);if(distance<0) distance+=total;
            return sample(distance,span,levels);
        }
    private:
        static float rawLength(Point3 span,unsigned levels) {
            if(!levels) return 0;
            return 8*span.x+4*span.y+4*span.z+
                   9*rawLength({span.x/3,span.y/3,span.z/3},levels-1);
        }
        static Point3 sample(float distance,Point3 span,unsigned levels) {
            static const uint8_t corners[]={0,4,6,7,6,2,3,7,5,4,5,1,3,2,0,1,0};
            const Point3 child{span.x/3,span.y/3,span.z/3};
            const float childLength=rawLength(child,levels-1);
            if(levels>1) {
                // Reach the opposite vertex of the first corner child, then
                // walk the center copy attached there. All deeper copies use
                // this same connected walk, with no jumps between generations.
                const float join=child.x+child.y+child.z+
                    4*rawLength({child.x/3,child.y/3,child.z/3},levels-2);
                if(distance>=join && distance<join+childLength) {
                    const auto p=sample(distance-join,child,levels-1);
                    return {p.x+child.x,p.y+child.y,p.z+child.z};
                }
                if(distance>=join+childLength) distance-=childLength;
            }
            unsigned visited=0;
            for(unsigned edge=0;edge<16;++edge) {
                const unsigned a=corners[edge],b=corners[edge+1];
                const Point3 from{a&1?span.x:0,a&2?span.y:0,a&4?span.z:0};
                if(!(visited&(1u<<a))) {
                    visited|=1u<<a;
                    if(distance<childLength) {
                        const auto p=sample(distance,child,levels-1);
                        return {from.x+(a&1?-p.x:p.x),from.y+(a&2?-p.y:p.y),from.z+(a&4?-p.z:p.z)};
                    }
                    distance-=childLength;
                }
                const unsigned axis=a^b;
                const float edgeLength=axis==1?span.x:axis==2?span.y:span.z;
                if(distance<edgeLength) {
                    const float t=distance/max(.00001f,edgeLength);
                    return {from.x+((b&1?span.x:0)-from.x)*t,
                            from.y+((b&2?span.y:0)-from.y)*t,
                            from.z+((b&4?span.z:0)-from.z)*t};
                }
                distance-=edgeLength;
            }
            return {0,0,0};
        }
    };

    // Shared volumetric rasterizer for fractal fields. The same world scale
    // applies on every axis, including the narrower cuboid. Feather only the
    // exterior boundary; interiors retain the material's full brightness.
    // The field/material callbacks own no framebuffers or physical LED maps.
    template <typename Field, typename Material>
    inline unsigned rasterFractalVolume(float unitsPerVoxel, float featherVoxels,
                                        Field field, Material material) {
        if (unitsPerVoxel <= 0.0f || featherVoxels <= 0.0f) return 0;
        const float inverseWidth = 1.0f / (unitsPerVoxel * featherVoxels);
        unsigned lit = 0;
        for (uint8_t z = 0; z < RNDR_Z; ++z) {
            for (uint8_t y = 0; y < RNDR_Y; ++y) {
                for (uint8_t x = 0; x < RNDR_X; ++x) {
                    const Point3 point{(x - RNDR_CX) * unitsPerVoxel,
                                       (y - RNDR_CY) * unitsPerVoxel,
                                       (z - RNDR_CZ) * unitsPerVoxel};
                    const FractalSample sample = field(point);
                    if (!isfinite(sample.distance) || !isfinite(sample.orbitTrap)) continue;
                    float coverage = constrain(1.0f - max(0.0f, sample.distance) * inverseWidth, 0.0f, 1.0f);
                    if (coverage <= 0.0f) continue;
                    coverage *= coverage * (3.0f - 2.0f * coverage);
                    CRGB color = material(sample, point);
                    color.nscale8(uint8_t(lroundf(coverage * 255.0f)));
                    setVoxel(x, y, z, color);
                    ++lit;
                }
            }
        }
        return lit;
    }

    // Opt-in cleanup for a single continuous object sampled on a coarse grid.
    // Four caller-owned bit masks, no heap/stack frame or full-color copy; retains the largest
    // face-connected component and removes detached raster/AA specks.
    inline unsigned keepLargestVoxelComponent(uint8_t* scratch,uint8_t minimumCoreBrightness=1) {
        constexpr unsigned Count=RNDR_X*RNDR_Y*RNDR_Z,Bytes=(Count+7)/8;
        if(!scratch)return 0;
        uint8_t* remaining=scratch;uint8_t* component=scratch+Bytes;
        uint8_t* largest=scratch+2*Bytes;uint8_t* all=scratch+3*Bytes;
        for(unsigned i=0;i<4*Bytes;++i)scratch[i]=0;
        const auto has=[](const uint8_t* bits,unsigned i){return (bits[i>>3]>>(i&7))&1;};
        const auto mark=[](uint8_t* bits,unsigned i){bits[i>>3]|=uint8_t(1u<<(i&7));};
        const auto remove=[](uint8_t* bits,unsigned i){bits[i>>3]&=uint8_t(~(1u<<(i&7)));};
        for(unsigned i=0;i<Count;++i){const CRGB c=getVoxel(i%RNDR_X,(i/RNDR_X)%RNDR_Y,i/(RNDR_X*RNDR_Y));
            if(c.r||c.g||c.b)mark(all,i);
            if(max(c.r,max(c.g,c.b))>=minimumCoreBrightness)mark(remaining,i);}
        unsigned best=0;
        for(unsigned seed=0;seed<Count;++seed){
            if(!has(remaining,seed))continue;
            for(unsigned j=0;j<Bytes;++j)component[j]=0;
            mark(component,seed);remove(remaining,seed);unsigned size=1;bool changed=true;
            while(changed){changed=false;
                for(unsigned sweep=0;sweep<2;++sweep)for(unsigned n=0;n<Count;++n){
                    const unsigned i=sweep?Count-1-n:n;if(!has(remaining,i))continue;
                    const unsigned x=i%RNDR_X,y=(i/RNDR_X)%RNDR_Y,z=i/(RNDR_X*RNDR_Y);
                    const bool adjacent=(x&&has(component,i-1))||(x+1<RNDR_X&&has(component,i+1))||
                        (y&&has(component,i-RNDR_X))||(y+1<RNDR_Y&&has(component,i+RNDR_X))||
                        (z&&has(component,i-RNDR_X*RNDR_Y))||(z+1<RNDR_Z&&has(component,i+RNDR_X*RNDR_Y));
                    if(adjacent){mark(component,i);remove(remaining,i);++size;changed=true;}
                }
            }
            if(size>best){best=size;for(unsigned j=0;j<Bytes;++j)largest[j]=component[j];}
        }
        // Keep AA around the chosen core, but do not reattach another bright
        // island via a barely visible one-voxel bridge.
        for(unsigned i=0;i<Count;++i){const CRGB color=getVoxel(i%RNDR_X,(i/RNDR_X)%RNDR_Y,i/(RNDR_X*RNDR_Y));
            if(max(color.r,max(color.g,color.b))>=minimumCoreBrightness&&!has(largest,i))remove(all,i);}
        bool changed=true;
        while(changed){changed=false;
            for(unsigned sweep=0;sweep<2;++sweep)for(unsigned n=0;n<Count;++n){
                const unsigned i=sweep?Count-1-n:n;if(!has(all,i)||has(largest,i))continue;
                const unsigned x=i%RNDR_X,y=(i/RNDR_X)%RNDR_Y,z=i/(RNDR_X*RNDR_Y);
                if((x&&has(largest,i-1))||(x+1<RNDR_X&&has(largest,i+1))||
                   (y&&has(largest,i-RNDR_X))||(y+1<RNDR_Y&&has(largest,i+RNDR_X))||
                   (z&&has(largest,i-RNDR_X*RNDR_Y))||(z+1<RNDR_Z&&has(largest,i+RNDR_X*RNDR_Y))){
                    mark(largest,i);++best;changed=true;
                }
            }
        }
        for(unsigned i=0;i<Count;++i)if(!has(largest,i))setVoxel(i%RNDR_X,(i/RNDR_X)%RNDR_Y,i/(RNDR_X*RNDR_Y),CRGB(0,0,0));
        return best;
    }

    // Draw an ellipse centered at center. Orthogonal semi-axis vectors set
    // its radii and plane. The reveal fraction advances in parameter angle.
    inline void drawEllipse3D(Point3 center, Point3 u, Point3 v, float reveal,
                              const CRGBPalette16 &palette, uint8_t hueOffset) {
        const float a = sqrtf(u.x*u.x + u.y*u.y + u.z*u.z);
        const float b = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
        if (a <= 0.0f || b <= 0.0f || reveal <= 0.0f) return;
        // Sample at most half a voxel apart, even on the faster part of an
        // eccentric ellipse. Omit the duplicate endpoint on a complete ring.
        const unsigned steps = max(8u, unsigned(ceilf(2.0f * TWO_PI * max(a, b))));
        const float visible = min(1.0f, reveal) * steps;
        for (unsigned i = 0; i < steps && i < visible; ++i) {
            const uint16_t phase = uint16_t((uint32_t(i) * 65536u) / steps);
            const float c = cos16(phase) / 32768.0f;
            const float s = sin16(phase) / 32768.0f;
            const uint8_t brightness = uint8_t(255.0f * min(1.0f, visible - i));
            const CRGB color = ColorFromPalette(palette, uint8_t((phase >> 8) + hueOffset),
                                               brightness, LINEARBLEND);
            drawWuVoxel(lroundf(256.0f * (center.x + u.x*c + v.x*s)),
                        lroundf(256.0f * (center.y + u.y*c + v.y*s)),
                        lroundf(256.0f * (center.z + u.z*c + v.z*s)), color);
        }
    }

    // ==========================================
    // 3D WU LINE (Fixed-Point Interpolation)
    // ==========================================
    inline void drawWuLine3D(int32_t x0_fp, int32_t y0_fp, int32_t z0_fp, int32_t x1_fp, int32_t y1_fp, int32_t z1_fp, CRGB col) {
        int32_t dx = x1_fp - x0_fp;
        int32_t dy = y1_fp - y0_fp;
        int32_t dz = z1_fp - z0_fp;
        
        // Calculate step count based on the largest integer-level displacement
        int32_t steps = max(abs(dx), max(abs(dy), abs(dz))) >> 8;

        if (steps == 0) {
            drawWuVoxel(x0_fp, y0_fp, z0_fp, col);
            return;
        }

        int32_t xInc = dx / steps;
        int32_t yInc = dy / steps;
        int32_t zInc = dz / steps;

        int32_t curX = x0_fp;
        int32_t curY = y0_fp;
        int32_t curZ = z0_fp;

        for (int32_t i = 0; i <= steps; i++) {
            drawWuVoxel(curX, curY, curZ, col);
            curX += xInc;
            curY += yInc;
            curZ += zInc;
        }
    }

    // ==========================================
    // 3D SDF LINE (Mathematically Perfect Capsule)
    // ==========================================
    inline void drawSdfLine3D(float x0, float y0, float z0, float x1, float y1, float z1, float radius, CRGB col, bool additive = true, bool preserveColor = false) {
        // 1. Line segment vector and squared length
        float dx = x1 - x0;
        float dy = y1 - y0;
        float dz = z1 - z0;
        float l2 = (dx*dx + dy*dy + dz*dz);

        // Precompute the inverse length for fast multiplication later
        float invL2 = (l2 > 0.0001f) ? (1.0f / l2) : 0.0f;

        // 2. AABB CULLING (The Ultimate Optimization)
        // We only check voxels that physically fall within the bounding box of the line.
        // We add 1.2f to the radius to account for the anti-aliasing blur falloff.
        float padding = radius + 1.2f; 
        
        int minX = max(0, (int)floorf(min(x0, x1) - padding));
        int maxX = min((int)RNDR_X - 1, (int)ceilf(max(x0, x1) + padding));
        int minY = max(0, (int)floorf(min(y0, y1) - padding));
        int maxY = min((int)RNDR_Y - 1, (int)ceilf(max(y0, y1) + padding));
        int minZ = max(0, (int)floorf(min(z0, z1) - padding));
        int maxZ = min((int)RNDR_Z - 1, (int)ceilf(max(z0, z1) + padding));

        float radiusSq = radius * radius;
        float paddedRadiusSq = padding * padding; 

        // 3. TARGETED RENDER LOOP
        for (int z = minZ; z <= maxZ; z++) {
            float fz = (float)z;
            float pz_A = fz - z0; // Loop Hoisting: Calculate Z once per layer
            
            for (int y = minY; y <= maxY; y++) {
                float fy = (float)y;
                float py_A = fy - y0; // Loop Hoisting: Calculate Y once per row
                
                for (int x = minX; x <= maxX; x++) {
                    float fx = (float)x;
                    float px_A = fx - x0;

                    // Vector Projection: Find closest point on the line segment
                    float t = 0.0f;
                    if (l2 > 0.0001f) {
                        float dotAP_AB = (px_A * dx) + (py_A * dy) + (pz_A * dz);
                        t = dotAP_AB * invL2;
                        t = max(0.0f, min(1.0f, t)); // Clamp to the ends of the segment
                    }

                    // Coordinates of the closest point on the line
                    float projX = x0 + t * dx;
                    float projY = y0 + t * dy;
                    float projZ = z0 + t * dz;

                    // Calculate squared distance from current voxel to the projection point
                    float dX = fx - projX;
                    float dY = fy - projY;
                    float dZ = fz - projZ;
                    float distSq = dX*dX + dY*dY + dZ*dZ;

                    // 4. DEFERRED SQUARE ROOT
                    if (distSq <= paddedRadiusSq) {
                        float dist = sqrtf(distSq);
                        
                        // SDF Coverage Math:
                        // If dist < radius, intensity is 1.0 (Solid core)
                        // If dist > radius, intensity fades to 0.0 over 1 voxel of distance
                        float intensity = 1.0f - (dist - radius);
                        intensity = max(0.0f, min(1.0f, intensity));
                        
                        if (intensity > 0.01f) {
                            CRGB drawn = col;
                            drawn.nscale8((uint8_t)(intensity * 255.0f));
                            
                            // Curved polylines can use max blending to avoid
                            // repeatedly brightening shared segment endpoints.
                            CRGB existing = getVoxel(x, y, z);
                            if (!additive && preserveColor) {
                                // Retain a whole incoming hue, rather than
                                // adding/maxing different channels into white.
                                if (max(drawn.r, max(drawn.g, drawn.b)) >
                                    max(existing.r, max(existing.g, existing.b))) setVoxel(x, y, z, drawn);
                                continue;
                            }
                            setVoxel(x, y, z, additive ? existing + drawn : CRGB(
                                max(existing.r, drawn.r), max(existing.g, drawn.g),
                                max(existing.b, drawn.b)));
                        }
                    }
                }
            }
        }
    }

    // Arbitrarily oriented spring with a curved centerline and fixed material
    // parameter. Ends taper into contact hubs; near-face turns flatten inside
    // the canvas rather than disappearing through its walls.
    inline Point3 bentSpringPoint(Point3 a,Point3 b,Point3 radial,Point3 bow,float radius,float turns,float u,Point3 planeA=Point3(),Point3 planeB=Point3()) {
        const Point3 delta{b.x-a.x,b.y-a.y,b.z-a.z};
        const float length=max(.001f,sqrtf(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z));
        Point3 axis{delta.x/length,delta.y/length,delta.z/length};
        const float wa=max(0.f,1-4*u),wb=max(0.f,4*u-3);
        if(planeA.x*planeA.x+planeA.y*planeA.y+planeA.z*planeA.z>.1f)axis={axis.x+wa*wa*(planeA.x-axis.x),axis.y+wa*wa*(planeA.y-axis.y),axis.z+wa*wa*(planeA.z-axis.z)};
        if(planeB.x*planeB.x+planeB.y*planeB.y+planeB.z*planeB.z>.1f)axis={axis.x+wb*wb*(planeB.x-axis.x),axis.y+wb*wb*(planeB.y-axis.y),axis.z+wb*wb*(planeB.z-axis.z)};
        const float norm=1/sqrtf(max(.000001f,axis.x*axis.x+axis.y*axis.y+axis.z*axis.z));axis={axis.x*norm,axis.y*norm,axis.z*norm};
        const float dot=radial.x*axis.x+radial.y*axis.y+radial.z*axis.z;
        radial={radial.x-dot*axis.x,radial.y-dot*axis.y,radial.z-dot*axis.z};
        float rn=sqrtf(radial.x*radial.x+radial.y*radial.y+radial.z*radial.z);
        if(rn<.001f){radial=fabsf(axis.x)<.8f?Point3{0,axis.z,-axis.y}:Point3{-axis.z,0,axis.x};rn=sqrtf(radial.x*radial.x+radial.y*radial.y+radial.z*radial.z);}
        radial={radial.x/rn,radial.y/rn,radial.z/rn};
        const Point3 side{axis.y*radial.z-axis.z*radial.y,axis.z*radial.x-axis.x*radial.z,axis.x*radial.y-axis.y*radial.x};
        const float angle=2*PI*turns*u,arch=sinf(PI*u),ca=cosf(angle),sa=sinf(angle);
        const Point3 center{a.x+delta.x*u+bow.x*arch,a.y+delta.y*u+bow.y*arch,a.z+delta.z*u+bow.z*arch};
        const Point3 direction{radial.x*ca+side.x*sa,radial.y*ca+side.y*sa,radial.z*ca+side.z*sa};
        float available=radius; // Full end turns; no pointed contact hubs.
        const float centers[3]={center.x,center.y,center.z},vectors[3]={direction.x,direction.y,direction.z};
        const float limits[3]={RNDR_X-1.f,RNDR_Y-1.f,RNDR_Z-1.f};
        for(unsigned k=0;k<3;++k)if(fabsf(vectors[k])>.0001f){const float room=vectors[k]>0?limits[k]-.25f-centers[k]:centers[k]-.25f;available=min(available,max(0.f,room/fabsf(vectors[k])));}
        return {center.x+available*direction.x,center.y+available*direction.y,center.z+available*direction.z};
    }
    template<class Material>
    inline void drawBentCoiledSpring(Point3 a,Point3 b,Point3 radial,Point3 bow,float radius,float turns,float wire,Material material,Point3 planeA=Point3(),Point3 planeB=Point3()) {
        const unsigned count=max(32u,unsigned(ceilf(turns*40)));float total=0;
        Point3 previous=bentSpringPoint(a,b,radial,bow,radius,turns,0,planeA,planeB);
        // Two passes measure real wire length, without a vertex buffer. Color
        // regions therefore retain equal length even when turns flatten/bend.
        for(unsigned i=1;i<=count;++i){const Point3 p=bentSpringPoint(a,b,radial,bow,radius,turns,float(i)/count,planeA,planeB);const float x=p.x-previous.x,y=p.y-previous.y,z=p.z-previous.z;total+=sqrtf(x*x+y*y+z*z);previous=p;}
        previous=bentSpringPoint(a,b,radial,bow,radius,turns,0,planeA,planeB);float length=0;
        for(unsigned i=1;i<=count;++i){const Point3 p=bentSpringPoint(a,b,radial,bow,radius,turns,float(i)/count,planeA,planeB);const float x=p.x-previous.x,y=p.y-previous.y,z=p.z-previous.z,segment=sqrtf(x*x+y*y+z*z);
            drawSdfLine3D(previous.x,previous.y,previous.z,p.x,p.y,p.z,wire,material((length+.5f*segment)/max(.001f,total)),false,true);length+=segment;previous=p;}
    }

    // Orthonormal plane frame shared by the two Fibonacci path renderers.
    // Directors move/rotate the frame; paths remain ordinary plane geometry.
    struct PlaneFrame3D {
        Point3 center,u,v;
        Point3 point(float x,float y) const {
            return {center.x+u.x*x+v.x*y,center.y+u.y*x+v.y*y,center.z+u.z*x+v.z*y};
        }
    };

    // The original Hinge Dance wall: sample its integer-rounded rays and write
    // the material unchanged at each selected voxel. Keep this explicit crisp
    // coverage option so ordinary hinges retain their established brightness.
    inline void drawHingedWall(unsigned faceAxis,unsigned facePosition,unsigned pinAxis,unsigned pinPosition,
                               float angle,const TextureState& texture) {
        const unsigned dimensions[3]={RNDR_X,RNDR_Y,RNDR_Z};
        const unsigned alongAxis=3-faceAxis-pinAxis;
        const int maxFace=dimensions[faceAxis]-1,maxPin=dimensions[pinAxis]-1;
        const unsigned arm=max(maxFace,maxPin);
        const int directionFace=facePosition==0?1:-1,directionPin=pinPosition==0?1:-1;
        const float sa=sinf(angle),ca=cosf(angle);
        for(unsigned u=0;u<dimensions[alongAxis];++u)for(unsigned v=0;v<=arm;++v) {
            uint8_t xyz[3];xyz[alongAxis]=u;
            xyz[faceAxis]=constrain(int(facePosition)+directionFace*int(lroundf(v*sa)),0,maxFace);
            xyz[pinAxis]=constrain(int(pinPosition)+directionPin*int(lroundf(v*ca)),0,maxPin);
            setVoxel(xyz[0],xyz[1],xyz[2],texture.getColor(xyz[0],xyz[1],xyz[2]));
        }
    }

    // Two halves of a wall attached to a cube-edge hinge. Fold about its
    // midline, carry the folded pair around the corner, then unfold on the
    // perpendicular wall. Width may interpolate during the carry on a cuboid.
    inline void foldedWallFrames(unsigned faceAxis,float facePosition,unsigned pinAxis,float pinPosition,
                                 float width,float foldAngle,float carryAngle,PlaneFrame3D* out) {
        const unsigned alongAxis=3-faceAxis-pinAxis;
        const float dimensions[3]={RNDR_X,RNDR_Y,RNDR_Z};
        const float inwardFace=facePosition==0?1:-1,inwardPin=pinPosition==0?1:-1;
        const float sf=sinf(foldAngle),cf=cosf(foldAngle),sc=sinf(carryAngle),cc=cosf(carryAngle);
        for(unsigned half=0;half<2;++half) {
            const float distance=width*(half?.75f:.25f);
            const float x=half?(distance-width*.5f)*sf:0;
            const float y=half?width*.5f+(distance-width*.5f)*cf:distance;
            const float dx=half?sf:0,dy=half?cf:1;
            float center[3]={},u[3]={},v[3]={};
            center[faceAxis]=facePosition+inwardFace*(x*cc+y*sc);
            center[pinAxis]=pinPosition+inwardPin*(y*cc-x*sc);
            center[alongAxis]=(dimensions[alongAxis]-1)*.5f;
            u[alongAxis]=1;
            v[faceAxis]=inwardFace*(dx*cc+dy*sc);v[pinAxis]=inwardPin*(dy*cc-dx*sc);
            out[half]={{center[0],center[1],center[2]},{u[0],u[1],u[2]},{v[0],v[1],v[2]}};
        }
    }

    // Finite oriented sheet, sharing SDF coverage and whole-hue overlap policy
    // with other core primitives. Material receives coordinates in the sheet.
    template<class Material>
    inline void drawPlanePatch(const PlaneFrame3D& frame,float halfU,float halfV,Material material,float thickness=.22f) {
        const Point3 n{frame.u.y*frame.v.z-frame.u.z*frame.v.y,frame.u.z*frame.v.x-frame.u.x*frame.v.z,frame.u.x*frame.v.y-frame.u.y*frame.v.x};
        for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x) {
            const float dx=x-frame.center.x,dy=y-frame.center.y,dz=z-frame.center.z;
            const float u=dx*frame.u.x+dy*frame.u.y+dz*frame.u.z,v=dx*frame.v.x+dy*frame.v.y+dz*frame.v.z;
            const float normal=dx*n.x+dy*n.y+dz*n.z;
            const float a=max(0.0f,fabsf(u)-halfU),b=max(0.0f,fabsf(v)-halfV),c=max(0.0f,fabsf(normal)-thickness);
            if(a>=1||b>=1||c>=1)continue;
            const float distance=sqrtf(a*a+b*b+c*c);
            if(distance>=1)continue;
            CRGB color=material(u,v);color.nscale8(uint8_t(255*(1-distance)));
            const CRGB old=getVoxel(x,y,z);
            if(max(color.r,max(color.g,color.b))>max(old.r,max(old.g,old.b)))setVoxel(x,y,z,color);
        }
    }

    inline unsigned drawGoldenScaffoldPlane(const PlaneFrame3D &plane,float halfU,float halfV,
                                             const TextureState &texture,uint8_t brightness=255) {
        unsigned segments=0;
        for(unsigned arm=0;arm<4;++arm) {
            float x=-1,y=-1,length=2;
            for(unsigned step=0;step<5;++step) {
                float endX=x,endY=y;
                if(step%4==0) endX+=length;
                else if(step%4==1) endY+=length;
                else if(step%4==2) endX-=length;
                else endY-=length;
                auto quarter=[&](float a,float b) -> Point3 {
                    if(arm==0) return plane.point(a*halfU,b*halfV);
                    if(arm==1) return plane.point(-b*halfU,a*halfV);
                    if(arm==2) return plane.point(-a*halfU,-b*halfV);
                    return plane.point(b*halfU,-a*halfV);
                };
                const auto from=quarter(x,y),to=quarter(endX,endY);
                CRGB color=texture.getFlowColor(uint8_t(step*36));
                if(brightness<255) color.nscale8(brightness);
                drawSdfLine3D(from.x,from.y,from.z,to.x,to.y,to.z,0,color,false,true);
                ++segments;x=endX;y=endY;length*=.618034f;
            }
        }
        return segments;
    }

    // A Fibonacci spiral built from tangent quarter-circles of radii
    // 1,1,2,3,5,8,13. Its 21x13 rectangle is centered and fitted without
    // stretching, so the recognizable spiral survives on rectangular faces.
    inline unsigned drawFibonacciSpiral3D(const PlaneFrame3D &plane,float halfU,float halfV,
                                           const TextureState &texture,uint8_t brightness=255) {
        const float scale=min(2*halfU/21,2*halfV/13);
        const unsigned radii[]={1,1,2,3,5,8,13};
        const int forwardX[]={1,0,-1,0},forwardY[]={0,1,0,-1};
        float x=0,y=0,travelled=0;
        unsigned segments=0;
        for(unsigned arc=0;arc<7;++arc) {
            const float r=radii[arc];
            const float fx=forwardX[arc%4],fy=forwardY[arc%4],lx=-fy,ly=fx;
            const float cx=x+lx*r,cy=y+ly*r;
            const unsigned samples=max(4u,unsigned(ceilf(PI*.5f*r*scale*3)));
            auto previous=plane.point((x+4.5f)*scale,(y-3.5f)*scale);
            for(unsigned sample=1;sample<=samples;++sample) {
                const float t=float(sample)/samples,angle=t*PI*.5f;
                const float a=cx-lx*r*cosf(angle)+fx*r*sinf(angle);
                const float b=cy-ly*r*cosf(angle)+fy*r*sinf(angle);
                const auto point=plane.point((a+4.5f)*scale,(b-3.5f)*scale);
                CRGB color=texture.getFlowColor(uint8_t(unsigned(255*(travelled+r*t)/33)));
                if(brightness<255) color.nscale8(brightness);
                drawSdfLine3D(previous.x,previous.y,previous.z,point.x,point.y,point.z,0,color,false,true);
                previous=point;++segments;
            }
            x+=r*(fx+lx);y+=r*(fy+ly);travelled+=r;
        }
        return segments;
    }

    // Reusable ribbon strip, sampled along its centerline. Each cross stroke
    // spans the supplied half-width vector; core SDF lines provide feathering.
    template<class CenterAt>
    inline void drawRibbon3D(CenterAt centerAt, Point3 halfWidth, unsigned samples,
                             const TextureState &texture, uint8_t colorOffset) {
        samples=max(2u,samples);
        for (unsigned i=0;i<=samples;++i) {
            const float t=float(i)/samples;
            const auto p=centerAt(t);
            const CRGB color=texture.getFlowColor(uint8_t(unsigned(colorOffset)+unsigned(t*96)));
            drawSdfLine3D(p.x-halfWidth.x,p.y-halfWidth.y,p.z-halfWidth.z,
                          p.x+halfWidth.x,p.y+halfWidth.y,p.z+halfWidth.z,.24f,color,false,true);
        }
    }

   inline void drawHyperbolicParaboloid(int offSet, int offsetSign, float rotX, float rotY, float rotZ, const TextureState &tex) {
        float hpOffsetSteps[RNDR_Z];
        float z_max = (float)(RNDR_Z - 1);
        
        for (int z = 0; z < RNDR_Z; z++) {
            float dist_from_center = fabsf((float)z - RNDR_CZ); 
            hpOffsetSteps[z] = (dist_from_center * 2.0f) / z_max; 
        }

        float radX = rotX * 0.0174532925f, radY = rotY * 0.0174532925f, radZ = rotZ * 0.0174532925f;
        float cx = cos(radX), sx = sin(radX), cy = cos(radY), sy = sin(radY), cz = cos(radZ), sz = sin(radZ);

        float y_max = (float)(RNDR_Y - 1);
        float x_max = (float)(RNDR_X - 1);

        for (int z = 0; z < RNDR_Z; z++) {
            float os = (float)(offsetSign * offSet) * hpOffsetSteps[z];
            int yA, yB;

            float z_ratio = (float)z / z_max;
            int y_inv = lroundf((1.0f - z_ratio) * y_max);
            int y_dir = lroundf(z_ratio * y_max);

            if (offsetSign == -1) {
                if (z < RNDR_Z / 2) { yA = y_inv + lroundf(os); yB = y_dir + lroundf(-os); }
                else                { yA = y_inv + lroundf(-os); yB = y_dir + lroundf(os); }
            } else {
                if (z < RNDR_Z / 2) { yA = y_dir + lroundf(os); yB = y_inv + lroundf(-os); }
                else                { yA = y_dir + lroundf(-os); yB = y_inv + lroundf(os); }
            }

            yA = constrain(yA, 0, (int)y_max); 
            yB = constrain(yB, 0, (int)y_max);
            
            float x0 = -RNDR_CX, y0 = (float)yA - RNDR_CY, z0 = (float)z - RNDR_CZ;
            float x1 = x_max - RNDR_CX, y1 = (float)yB - RNDR_CY, z1 = (float)z - RNDR_CZ;

            auto rotatePt = [&](float &px, float &py, float &pz) {
                float ry1 = py * cx - pz * sx, rz1 = py * sx + pz * cx, rx1 = px;
                float rx2 = rx1 * cy + rz1 * sy, rz2 = -rx1 * sy + rz1 * cy, ry2 = ry1;
                px = rx2 * cz - ry2 * sz; py = rx2 * sz + ry2 * cz; pz = rz2;
            };

            rotatePt(x0, y0, z0); rotatePt(x1, y1, z1);
            
            drawFastLine3D((int)lroundf(x0 + RNDR_CX), (int)lroundf(y0 + RNDR_CY), (int)lroundf(z0 + RNDR_CZ),
                           (int)lroundf(x1 + RNDR_CX), (int)lroundf(y1 + RNDR_CY), (int)lroundf(z1 + RNDR_CZ), tex);
        }
    }

    // ==========================================
    // SPHERE
    // ==========================================
    // Visit the bounded volume of a sphere or a horizontally scaled sphere.
    // A coverage sampler can turn the squared distance into a shell, solid,
    // or soft particle without owning another voxel traversal.
    template <typename Plot>
    inline void rasterSphere(Point3 center, float outer, Plot plot,
                             float horizontalScale = 1.0f, bool wrapX = false) {
        const float horizontalOuter = outer * horizontalScale;
        const float inverseScale = 1.0f / horizontalScale;
        const float outerSq = outer * outer;
        const int firstX = int(ceilf(center.x - horizontalOuter));
        const int lastX = int(floorf(center.x + horizontalOuter));
        const int firstY = max(0, int(ceilf(center.y - horizontalOuter)));
        const int lastY = min(RNDR_Y - 1, int(floorf(center.y + horizontalOuter)));
        const int firstZ = max(0, int(ceilf(center.z - outer)));
        const int lastZ = min(RNDR_Z - 1, int(floorf(center.z + outer)));
        for (int x = firstX; x <= lastX; ++x) {
            if (!wrapX && (x < 0 || x >= RNDR_X)) continue;
            const int voxelX = wrapX ? (x % RNDR_X + RNDR_X) % RNDR_X : x;
            const float dx = (x - center.x) * inverseScale;
            for (int y = firstY; y <= lastY; ++y) {
                const float dy = (y - center.y) * inverseScale;
                const float xySq = dx * dx + dy * dy;
                for (int z = firstZ; z <= lastZ; ++z) {
                    const float dz = z - center.z;
                    const float distanceSq = xySq + dz * dz;
                    if (distanceSq < outerSq) plot(voxelX, y, z, distanceSq);
                }
            }
        }
    }

    // Project along Y, feathering each strand at the two surface crossings.
    // This preserves the lateral silhouette of a front-facing sphere mask.
    template <typename VisitColumn>
    inline void rasterDepthFeatheredSphere(float radius, VisitColumn visitColumn) {
        for (int z = 0; z < RNDR_Z; ++z) {
            const float dz = z - RNDR_CZ;
            for (int x = 0; x < RNDR_X; ++x) {
                const float dx = x - RNDR_CX;
                const float spanSq = radius * radius - dx * dx - dz * dz;
                if (spanSq > 0.0f) visitColumn(x, z, sqrtf(spanSq));
            }
        }
    }

    inline float depthFeatheredCoverage(float span, float depth) {
        return constrain(span - fabsf(depth) + 0.5f, 0.0f, 1.0f);
    }

    inline int sphereShell(float distanceSq) {
        return sqrt16(uint16_t(4.0f * distanceSq));
    }

    inline void drawSphere(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true) {
        if (radius < 0) return;
        const Point3 center{int(cx * 2.0f) * 0.5f, int(cy * 2.0f) * 0.5f, int(cz * 2.0f) * 0.5f};
        const int ir = int(radius * 2.0f);
        if (eraseBackground) clearAll();
        rasterSphere(center, ir * 0.5f + 1.0f, [&](int x, int y, int z, float distanceSq) {
            const auto coverage = getCoverage(sphereShell(distanceSq) - ir, 0,
                                              mode == RENDER_WIREFRAME ? RENDER_SHELL : mode);
            if (coverage == 0) return;
            CRGB color = tex.getColor(x, y, z);
            if (coverage < 255) color.nscale8(coverage);
            setVoxel(x, y, z, color);
        });
    }

    // ==========================================
    // OVOID (The Pill / Capsule)
    // ==========================================
    inline void drawOvoid(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true) {
        if (radius < 0) return;
        
        float h = radius * 1.25f; 

        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    float fx = (float)rx / 256.0f;
                    float fy = (float)ry / 256.0f;
                    float fz = (float)rz / 256.0f;

                    float pz_clamped = constrain(fz, -h, h);
                    float dz = fz - pz_clamped;
                    float dist3D = sqrtf(fx*fx + fy*fy + dz*dz);
                    
                    int d_surface = (int)roundf((dist3D - radius) * 2.0f);
                    uint8_t coverage = getCoverage(d_surface, 0, mode == RENDER_WIREFRAME ? RENDER_SHELL : mode, 2);

                    if (coverage > 0) {
                        CRGB color = tex.getColor(x, y, z);
                        if (coverage < 255) color.nscale8(coverage);
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }

   // ==========================================
    // BOX
    // ==========================================
    inline void drawBox(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true, float aspectZ = 1.0f) {
        if (radius <= 0) return;
        
        float rx = radius;
        float ry = radius;
        float rz = radius * aspectZ; // Native Z-Stretch 

        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx_rot = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry_rot = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz_rot = rz2;

                    // Evaluate physical bounds using the rotated coordinate space
                    float dx = fabsf((float)rx_rot / 256.0f);
                    float dy = fabsf((float)ry_rot / 256.0f);
                    float dz = fabsf((float)rz_rot / 256.0f);

                    float sd_x = dx - rx;
                    float sd_y = dy - ry;
                    float sd_z = dz - rz;

                    float d1 = sd_x, d2 = sd_y, d3 = sd_z, t;
                    // Sort descending to find the primary face and secondary edge distances
                    if (d1 < d2) { t = d1; d1 = d2; d2 = t; }
                    if (d1 < d3) { t = d1; d1 = d3; d3 = t; }
                    if (d2 < d3) { t = d2; d2 = d3; d3 = t; }

                    int d_surface = (int)roundf(d1 * 2.0f);
                    int d_edge = (int)roundf(d2 * 2.0f);

                    uint8_t coverage = getCoverage(d_surface, d_edge, mode, 2);

                    if (coverage > 0) {
                        CRGB color = tex.getColor(x, y, z);
                        if (coverage < 255) color.nscale8(coverage); 
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }


    // Rasterize a voxel-aligned box. Callers choose how to shade and
    // composite the covered voxels.
    template <typename Plot>
    inline void rasterFastBox(uint8_t x0, uint8_t y0, uint8_t z0,
                              uint8_t x1, uint8_t y1, uint8_t z1,
                              RenderMode mode, Plot plot) {
        for (uint8_t x = x0; x <= x1; ++x) {
            for (uint8_t y = y0; y <= y1; ++y) {
                for (uint8_t z = z0; z <= z1; ++z) {
                    const uint8_t boundaryHits =
                        (x == x0 || x == x1) + (y == y0 || y == y1) + (z == z0 || z == z1);
                    if (mode == RENDER_SOLID ||
                        (mode == RENDER_SHELL && boundaryHits >= 1) ||
                        (mode == RENDER_WIREFRAME && boundaryHits >= 2)) {
                        plot(x, y, z);
                    }
                }
            }
        }
    }

    inline void drawFastBox(uint8_t x0, uint8_t y0, uint8_t z0, uint8_t x1, uint8_t y1, uint8_t z1, RenderMode mode, const TextureState &tex) {
        rasterFastBox(x0, y0, z0, x1, y1, z1, mode, [&](uint8_t x, uint8_t y, uint8_t z) {
            setVoxel(x, y, z, tex.getColor(x, y, z));
        });
    }

    // A solid cube grows away from its anchor. Coverage multiplies where
    // two or three partially filled faces meet.
    inline void drawCornerCube(int x, int y, int z, bool towardLowX, bool towardLowY,
                               bool towardLowZ, float edge, CRGB color) {
        const int span = int(ceilf(edge)) - 1;
        const int outerX = x + (towardLowX ? -span : span);
        const int outerY = y + (towardLowY ? -span : span);
        const int outerZ = z + (towardLowZ ? -span : span);
        const float partial = edge - span;
        const uint8_t coverage[] = {255, uint8_t(255.0f * partial),
            uint8_t(255.0f * partial * partial), uint8_t(255.0f * partial * partial * partial)};
        rasterFastBox(min(x, outerX), min(y, outerY), min(z, outerZ),
                      max(x, outerX), max(y, outerY), max(z, outerZ), RENDER_SOLID,
                      [&](uint8_t vx, uint8_t vy, uint8_t vz) {
            const uint8_t light = coverage[(vx == outerX) + (vy == outerY) + (vz == outerZ)];
            if (light == 0) return;
            CRGB voxel = color;
            if (light < 255) voxel.nscale8(light);
            setVoxel(vx, vy, vz, voxel);
        });
    }

    template <typename ColorAt>
    inline void paintPlane(uint8_t axis, uint8_t layer, ColorAt colorAt) {
        const uint8_t dimensions[] = {RNDR_X, RNDR_Y, RNDR_Z};
        if (axis >= 3 || layer >= dimensions[axis]) return;
        const uint8_t uAxis = axis == 0 ? 1 : 0;
        const uint8_t vAxis = axis == 2 ? 1 : 2;
        uint8_t position[3];
        position[axis] = layer;
        for (uint8_t u = 0; u < dimensions[uAxis]; ++u) {
            position[uAxis] = u;
            for (uint8_t v = 0; v < dimensions[vAxis]; ++v) {
                position[vAxis] = v;
                setVoxel(position[0], position[1], position[2], colorAt(position[0], position[1], position[2]));
            }
        }
    }

    // Gauge=1 on a regular polygon with unit circumradius. Rotation points
    // toward a vertex; four sides at zero rotation form a diamond.
    inline float regularPolygonGauge(float x,float y,unsigned sides,float rotation) {
        if(sides<3)return 1e9f;
        const float sector=TWO_PI/sides;
        float angle=fmodf(atan2f(y,x)-rotation,sector);if(angle<0)angle+=sector;
        return sqrtf(x*x+y*y)*cosf(angle-sector*.5f)/cosf(sector*.5f);
    }
    // Exact ray gauge for a concave star with alternating outer/inner vertices.
    // The angle is fixed by the caller; changing radius expands, never rotates.
    inline float starPolygonGauge(float x,float y,unsigned points,float innerRatio) {
        const float half=PI/points,sector=2*half;
        float angle=fmodf(atan2f(y,x),sector);if(angle<0)angle+=sector;
        if(angle>half)angle=sector-angle;
        const float slope=(1-innerRatio*cosf(half))/(innerRatio*sinf(half));
        return sqrtf(x*x+y*y)*(cosf(angle)+slope*sinf(angle));
    }
    inline float contourFillCoverage(float gauge,float radius,float scale,float inverseGradient,float feather=.75f) {
        return constrain(.5f+(radius-gauge)*scale*inverseGradient/feather,0.f,1.f);
    }

    // Paint every surface voxel exactly once, including edges and corners.
    // Face materials return an unwrapped palette coordinate on a common basis;
    // neighboring faces blend that coordinate in a narrow seam strip. This
    // avoids black borders, competing edge writes and RGB whitening. No interior
    // voxels or brightness scaling are introduced by this geometry mapping.
    template<class Field,class Material>
    inline void paintCubeSurface(Field field,Material material,float seamVoxels=1.25f) {
        const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
        for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){
            if(x&&y&&z&&x<RNDR_X-1&&y<RNDR_Y-1&&z<RNDR_Z-1)continue;
            const unsigned p[3]={x,y,z};float sum=0,weights=0;
            for(unsigned axis=0;axis<3;++axis){
                const float distance=min(p[axis],dims[axis]-1-p[axis]);
                const float weight=constrain(1-distance/seamVoxels,0.f,1.f);
                if(weight<=0)continue;
                const unsigned ua=axis==0?1:0,va=axis==2?1:2;
                const float hu=(dims[ua]-1)*.5f,hv=(dims[va]-1)*.5f;
                const float scale=min(hu,hv);
                const bool high=p[axis]>(dims[axis]-1)*.5f;
                float u=(p[ua]-hu)/scale,v=(p[va]-hv)/scale;
                if((axis==0&&!high)||(axis==1&&high)||(axis==2&&!high))u=-u;
                sum+=weight*field(axis*2+unsigned(high),u,v,scale);weights+=weight;
            }
            setVoxel(x,y,z,material(sum/weights));
        }
    }

    // Fill a centered horizontal patch with a one-voxel soft boundary.
    // The same coverage can be copied to multiple heights by the caller.
    template <typename Plot>
    inline void rasterHorizontalPatch(float halfWidth, float halfDepth, bool disc, Plot plot) {
        const float radius = min(halfWidth, halfDepth);
        for (int y = 0; y < RNDR_Y; ++y) {
            const float dy = fabsf(y - RNDR_CY);
            const float row = min(1.0f, halfDepth - dy + 0.5f);
            if (row <= 0.0f) continue;
            for (int x = 0; x < RNDR_X; ++x) {
                const float dx = fabsf(x - RNDR_CX);
                const float coverage = disc ? min(1.0f, radius - sqrtf(dx * dx + dy * dy) + 0.5f)
                    : row * min(1.0f, halfWidth - dx + 0.5f);
                if (coverage > 0.0f) plot(x, y, uint8_t(255.0f * coverage));
            }
        }
    }

    // ==========================================
    // TETRAHEDRON (Fast Fixed-Point Z-Scale)
    // ==========================================
    inline void drawTetrahedron(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true, float aspectZ = 1.0f) {
        if (radius < 0) return;
        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        int16_t ir = radius * 256.0f;
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);
        
        // Optimize slow division into a fast fixed-point multiplier
        int32_t invAspect_fp = (int32_t)((1.0f / aspectZ) * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;
                    
                    // Fast optional stretch
                    if (aspectZ != 1.0f) z0 = (int16_t)((z0 * invAspect_fp) >> 8); 

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    int16_t v[4] = {(int16_t)(-rx - ry - rz), (int16_t)(-rx + ry + rz), (int16_t)(rx - ry + rz), (int16_t)(rx + ry - rz)};
                    int16_t max1 = -32767, max2 = -32767;
                    for (int i = 0; i < 4; i++) {
                        if (v[i] > max1) { max2 = max1; max1 = v[i]; }
                        else if (v[i] > max2) { max2 = v[i]; }
                    }

                    int d_surface = (max1 - ir) / 128;
                    int d_edge = (max2 - ir) / 128;
                   
                    //uint8_t coverage = getCoverage(d_surface, d_edge, mode, 2);
                    // Safely soften the wireframe aliasing by widening the blur kernel when stretched
                    int blurRadius = (aspectZ > 1.2f && mode == RENDER_WIREFRAME) ? 3 : 2;
                    uint8_t coverage = getCoverage(d_surface, d_edge, mode, blurRadius);

                    if (coverage > 0) {
                        CRGB color = tex.getColor(x, y, z);
                        if (coverage < 255) color.nscale8(coverage);
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }

    enum class CornerPyramidMode {FourCorners,EightCorners};

    // Four right corner tetrahedra complement an inscribed regular tetrahedron.
    // At progress=1 their triangular bases meet its complete faces, exactly
    // partitioning the surrounding box. Progress advances inward from corners.
    inline FractalSample tetrahedronCornerPyramidField(Point3 p,float radius,float progress,
                                                       bool complementary=false,float aspectZ=1,
                                                       CornerPyramidMode mode=CornerPyramidMode::FourCorners){
        const float x=complementary?-p.x:p.x,y=p.y,z=p.z/aspectZ;
        const float face=mode==CornerPyramidMode::FourCorners?
            max(max(-x-y-z,-x+y+z),max(x-y+z,x+y-z)):fabsf(x)+fabsf(y)+fabsf(z);
        const float normal=sqrtf(2+1/(aspectZ*aspectZ));
        const float pyramid=(3*radius-face-2*radius*progress)/normal;
        const float box=max(max(fabsf(x)-radius,fabsf(y)-radius),(fabsf(z)-radius)*aspectZ);
        return {max(pyramid,box),0};
    }
    // Use the same two-face coverage rule as the classic tetrahedron for
    // corner-pyramid wireframes. Sample every individual pyramid so shared
    // boundaries remain visible; take maximum coverage rather than adding RGB.
    inline uint8_t tetrahedronCornerPyramidWireCoverage(Point3 p,float radius,float progress,
                                                        bool complementary=false,float aspectZ=1,
                                                        CornerPyramidMode mode=CornerPyramidMode::FourCorners){
        const float normal=sqrtf(2+1/(aspectZ*aspectZ));
        uint8_t coverage=0;
        for(unsigned corner=0;corner<8;++corner){
            const float x=corner&1?1.f:-1.f,y=corner&2?1.f:-1.f,z=corner&4?1.f:-1.f;
            if(mode==CornerPyramidMode::FourCorners&&x*y*z>0)continue;
            const float sx=complementary?-x:x;
            const float qx=radius-sx*p.x,qy=radius-y*p.y,qz=radius*aspectZ-z*p.z;
            const float faces[4]={-qx,-qy,-qz,(qx+qy+qz/aspectZ-2*radius*progress)/normal};
            float first=-1e9f,second=-1e9f;
            for(float face:faces){if(face>first){second=first;first=face;}else second=max(second,face);}
            const uint8_t value=getCoverage(int(lroundf(first*2)),int(lroundf(second*2)),RENDER_WIREFRAME,2);
            coverage=max(coverage,value);
        }
        return coverage;
    }

    inline void drawTetrahedronCornerPyramids(float radius,float progress,bool complementary,
                                             const TextureState& texture,float aspectZ=1,
                                             CornerPyramidMode mode=CornerPyramidMode::FourCorners,
                                             RenderMode renderMode=RENDER_SOLID){
        if(radius<=0||progress<=0||aspectZ<=0)return;
        progress=constrain(progress,0.f,1.f);
        if(renderMode==RENDER_WIREFRAME){
            for(uint8_t z=0;z<RNDR_Z;++z)for(uint8_t y=0;y<RNDR_Y;++y)for(uint8_t x=0;x<RNDR_X;++x){
                const uint8_t coverage=tetrahedronCornerPyramidWireCoverage(
                    {x-RNDR_CX,y-RNDR_CY,z-RNDR_CZ},radius,progress,complementary,aspectZ,mode);
                if(!coverage)continue;
                CRGB color=texture.getColor(x,y,z);if(coverage<255)color.nscale8(coverage);
                setVoxel(x,y,z,color);
            }
            return;
        }
        rasterFractalVolume(1,.65f,[&](Point3 p){
            return tetrahedronCornerPyramidField(p,radius,progress,complementary,aspectZ,mode);
        },[&](FractalSample,Point3 p){
            return texture.getColor(uint8_t(lroundf(p.x+RNDR_CX)),uint8_t(lroundf(p.y+RNDR_CY)),uint8_t(lroundf(p.z+RNDR_CZ)));
        });
    }

    // ==========================================
    // OCTAHEDRON (Fast Fixed-Point Z-Scale)
    // ==========================================
    inline void drawOctahedron(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true, float aspectZ = 1.0f) {
        if (radius < 0) return;
        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        int16_t ir = radius * 256.0f;
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);
        
        // Optimize slow division into a fast fixed-point multiplier
        int32_t invAspect_fp = (int32_t)((1.0f / aspectZ) * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;
                    
                    // Fast optional stretch
                    if (aspectZ != 1.0f) z0 = (int16_t)((z0 * invAspect_fp) >> 8);

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    int16_t abs_rx = abs(rx), abs_ry = abs(ry), abs_rz = abs(rz);
                    int d_surface = ((abs_rx + abs_ry + abs_rz) - ir) / 128;
                    int d_edge = min(abs_rx, min(abs_ry, abs_rz)) / 128;

                    //uint8_t coverage = getCoverage(d_surface, d_edge, mode, 2);
                    // Safely soften the wireframe aliasing by widening the blur kernel when stretched
                    int blurRadius = (aspectZ > 1.2f && mode == RENDER_WIREFRAME) ? 3 : 2;
                    uint8_t coverage = getCoverage(d_surface, d_edge, mode, blurRadius);

                    if (coverage > 0) {
                        CRGB color;
                        if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::Gray)) {
                            color = (rx > 0) ? tex.palette[1] : tex.palette[2]; 
                        } else {
                            color = tex.getColor(x, y, z);
                        }
                        if (coverage < 255) color.nscale8(coverage); 
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                } 
            } 
        } 
    }

    // ==========================================
    // MERKABA (Dynamically Centered)
    // ==========================================
    inline void drawMerkaba(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState& tex, float rotX, float rotY, float rotZ, bool eraseBackground = true) {
        if (radius <= 0) return; 
        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        int16_t ir = (int16_t)(radius * 256.0f); 
        const int16_t LINE_THICKNESS = 400;  
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    int16_t d1 = max4(-rx-ry-rz, -rx+ry+rz, rx-ry+rz, rx+ry-rz) - ir;
                    int16_t d2 = max4(rx+ry+rz, rx-ry-rz, -rx+ry-rz, -rx-ry+rz) - ir;

                    int16_t d_union = min(d1, d2);
                    int16_t abs_d = abs(d_union);

                    if (abs_d < LINE_THICKNESS) {
                        uint8_t brightness = map(abs_d, 0, LINE_THICKNESS, 255, 0); 
                        CRGB color;
                        if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::White)) {
                            uint8_t octant = ((rx > 0) << 2) | ((ry > 0) << 1) | (rz > 0);
                            uint8_t pair = (octant < 4) ? octant : (~octant & 0x07);
                            CRGB pairColors[4] = { tex.palette[1], tex.palette[2], tex.palette[3], tex.palette[4] };
                            color = pairColors[pair];
                        } 
                        else if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::Gray)) {
                            color = (d1 < d2) ? tex.palette[1] : tex.palette[2];
                        } else {
                            color = tex.getColor(x, y, z);
                        }

                        color.nscale8(brightness); 
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }

    // ==========================================
    // TORUS (Dynamically Centered)
    // ==========================================
  inline void drawTorus(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true) {
    if (radius <= 0) return;
    uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
    int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
    
    int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);
    float tube_radius = 1.5f;

    for (uint8_t x = 0; x < RNDR_X; x++) {
        int16_t x0 = (x * 256) - cx_fp;
        int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
        for (uint8_t y = 0; y < RNDR_Y; y++) {
            int16_t y0 = (y * 256) - cy_fp;
            int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
            for (uint8_t z = 0; z < RNDR_Z; z++) {
                int16_t z0 = (z * 256) - cz_fp;

                int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                int16_t rz = rz2;

                float fx = (float)rx / 256.0f;
                float fy = (float)ry / 256.0f;
                float fz = (float)rz / 256.0f;

                float dist2D = sqrtf(fx*fx + fz*fz); 
                float q = dist2D - radius;
                float dist3D = sqrtf(q*q + fy*fy); 
                
                int d_surface = (int)roundf((dist3D - tube_radius) * 2.0f);
                uint8_t coverage = getCoverage(d_surface, d_surface, mode == RENDER_WIREFRAME ? RENDER_SHELL : mode, 2);

                if (coverage > 0) {
                    CRGB color = tex.getColor(x, y, z);
                    if (coverage < 255) color.nscale8(coverage);
                    setVoxel(x, y, z, color);
                } else if (eraseBackground) {
                    setVoxel(x, y, z, CRGB::Black);
                }
            }
        }
    }
}

   // ==========================================
    // CYLINDER (Dynamically Centered - Solid Color Hack)
    // ==========================================
    inline void drawCylinder(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true, float = 1.0f) {
        if (radius <= 0) return;
        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        
        float half_height = (RNDR_Z / 2.0f) - 0.5f; 
        float thickness_radius = radius * 0.707106f; 
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    float fx = (float)rx / 256.0f;
                    float fy = (float)ry / 256.0f;
                    float fz = (float)rz / 256.0f;

                    float dist2D = sqrtf(fx*fx + fy*fy);
                    float d_body = dist2D - thickness_radius;
                    float d_cap = fabsf(fz) - half_height;
                    
                    int d_surface = (int)roundf(max(d_body, d_cap) * 2.0f);
                    int d_edge = (int)roundf(min(d_body, d_cap) * 2.0f);
                    
                    uint8_t coverage = getCoverage(d_surface, d_edge, mode, 2);

                    if (coverage > 0) {
                        CRGB color;
                        if (tex.cylinderCaps) {
                            const TextureState &material = d_cap > d_body ? *tex.cylinderCaps : tex;
                            color = material.getColor(x, y, z);
                        } else if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::Gray)) {
                            bool isEndCap = (d_cap > d_body);
                            bool isMatrixBoundary = (x == 0 || x == RNDR_X - 1 || y == 0 || y == RNDR_Y - 1 || z == 0 || z == RNDR_Z - 1);
                            color = (isEndCap || isMatrixBoundary) ? tex.palette[1] : tex.palette[2];
                        } else {
                            color = tex.getColor(x, y, z);
                        }
                        if (coverage < 255) color.nscale8(coverage);
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }

    // ==========================================
    // HEMISPHERE HOURGLASS (Dynamically Centered)
    // ==========================================
   inline void drawHemisphereHourglass(float cx, float cy, float cz, float radius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true) {
    if (radius <= 0) return;
    uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
    int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
    
    float max_radius = radius; 
    int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

    for (uint8_t x = 0; x < RNDR_X; x++) {
        int16_t x0 = (x * 256) - cx_fp;
        int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
        for (uint8_t y = 0; y < RNDR_Y; y++) {
            int16_t y0 = (y * 256) - cy_fp;
            int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
            for (uint8_t z = 0; z < RNDR_Z; z++) {
                int16_t z0 = (z * 256) - cz_fp;

                int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                int16_t rz = rz2;

                float fx = (float)rx / 256.0f;
                float fy = (float)ry / 256.0f;
                float fz = (float)rz / 256.0f;

                float sphere_center_z = (fz > 0) ? max_radius : -max_radius;
                float dz = fz - sphere_center_z;
                
                float dist3D = sqrtf(fx*fx + fy*fy + dz*dz);
                
                float d_sphere = dist3D - max_radius; 
                float d_cap = fabsf(fz) - max_radius;   
                
                //int d_surface = (int)roundf(max(d_sphere, d_cap) * 2.0f);
                //int d_edge = (int)roundf(min(fabsf(d_sphere), fabsf(d_cap)) * 2.0f); 
                int d_surface = (int)roundf(max(d_sphere, d_cap) * 2.0f);
                int d_edge = (int)roundf(min(d_sphere, d_cap) * 2.0f);
                
                uint8_t coverage = getCoverage(d_surface, d_edge, mode, 2);

               if (coverage > 0) {
                    CRGB color;
                   if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::Gray)) {
                        if (d_cap > d_sphere) {
                            color = (fz > 0) ? tex.palette[1] : tex.palette[2]; // The Caps
                        } else {
                            color = tex.palette[3]; // The Body uses the 3rd Accent Color!
                        }
                    } else {
                        color = tex.getColor(x, y, z);
                    }
                    
                    if (coverage < 255) color.nscale8(coverage);
                    setVoxel(x, y, z, color);
                } else if (eraseBackground) {
                    setVoxel(x, y, z, CRGB::Black);
                }
            }
        }
    }
}
// ==========================================
    // HOURGLASS (Opposing Cones - Solid/Shell Only)
    // ==========================================
    inline void drawHourglass(float cx, float cy, float cz, float maxRadius, RenderMode mode, const TextureState &tex, float rotX, float rotY, float rotZ, bool eraseBackground = true, float aspectZ = 1.0f) {
        if (maxRadius <= 0) return;
        
        uint16_t angX = (uint32_t)(rotX * 182.0444f), angY = (uint32_t)(rotY * 182.0444f), angZ = (uint32_t)(rotZ * 182.0444f);
        int16_t cxf = cos16(angX), sxf = sin16(angX), cyf = cos16(angY), syf = sin16(angY), czf = cos16(angZ), szf = sin16(angZ);
        
        float half_height = (RNDR_Z / 2.0f) - 0.5f; 
        
        int32_t cx_fp = (int32_t)(cx * 256.0f), cy_fp = (int32_t)(cy * 256.0f), cz_fp = (int32_t)(cz * 256.0f);

        for (uint8_t x = 0; x < RNDR_X; x++) {
            int16_t x0 = (x * 256) - cx_fp;
            int32_t x0_cyf = (int32_t)x0 * cyf, x0_syf = (int32_t)x0 * syf;
            for (uint8_t y = 0; y < RNDR_Y; y++) {
                int16_t y0 = (y * 256) - cy_fp;
                int32_t y0_cxf = (int32_t)y0 * cxf, y0_sxf = (int32_t)y0 * sxf;
                for (uint8_t z = 0; z < RNDR_Z; z++) {
                    int16_t z0 = (z * 256) - cz_fp;

                    int16_t ry1 = (y0_cxf - (int32_t)z0 * sxf) >> 15;
                    int16_t rz1 = (y0_sxf + (int32_t)z0 * cxf) >> 15;
                    int16_t rx2 = (x0_cyf + (int32_t)rz1 * syf) >> 15;
                    int16_t rz2 = (-x0_syf + (int32_t)rz1 * cyf) >> 15;

                    int16_t rx = (((int32_t)rx2 * czf) - ((int32_t)ry1 * szf)) >> 15;
                    int16_t ry = (((int32_t)rx2 * szf) + ((int32_t)ry1 * czf)) >> 15;
                    int16_t rz = rz2;

                    float fx = (float)rx / 256.0f;
                    float fy = (float)ry / 256.0f;
                    float fz = (float)rz / 256.0f;

                    float absZ = fabsf(fz);
                    
                    // 1. THE DRAMATIC POINT TAPER MATH
                    // A pure linear cone creates a fat "4-high" cylinder in the center due to matrix rasterization.
                    // We blend 70% linear with 30% square root. This physically forces the radius to 
                    // jump out immediately at layer 6 and 9, creating a razor-sharp 2-layer high point.
                    float normZ = absZ / half_height;
                    float targetRadius = maxRadius * ((normZ * 0.7f) + (sqrtf(normZ) * 0.3f));
                    
                    float dist2D = sqrtf(fx*fx + fy*fy);
                    float d_body = dist2D - targetRadius;
                    float d_cap = absZ - half_height; 
                    
                    int d_surface = (int)roundf(max(d_body, d_cap) * 2.0f);
                    
                    // Wireframe math safely bypassed, pass 0 to edge
                    uint8_t coverage = getCoverage(d_surface, 0, mode, 2);

                    if (coverage > 0) {
                        CRGB color;
                        if (tex.mode == MODE_SOLID && tex.palette[0] == CRGB(CRGB::Gray)) {
                            color = (fz > 0) ? tex.palette[1] : tex.palette[2];
                        } else {
                            color = tex.getColor(x, y, z);
                        }
    
                        if (coverage < 255) color.nscale8(coverage);
                        setVoxel(x, y, z, color);
                    } else if (eraseBackground) {
                        setVoxel(x, y, z, CRGB::Black);
                    }
                }
            }
        }
    }
    // ==========================================
    // SINE WAVES
    // ==========================================
    inline float sineWaveHeight(float distance, float angleScale, uint16_t phase, float amplitude) {
        const uint16_t angle = uint16_t(int32_t(distance * angleScale));
        return amplitude * float(sin16(angle - phase)) / 32767.0f;
    }

    inline void drawSineWave(float amplitude, int periodDegrees, int phaseShiftDegrees, float verticalShift, float uShift, float vShift, int orientation, WaveShape shape, const TextureState &tex) {
        float angleScale = (360.0f / (float)periodDegrees) * 4096.0f;
        uint16_t phaseShift16 = (uint16_t)(((uint32_t)phaseShiftDegrees * 65536) / 360);

        uint8_t limitU, limitV, limitW;
        if (orientation == 2) { limitU = RNDR_X; limitV = RNDR_Y; limitW = RNDR_Z; }      // AXIS_Z
        else if (orientation == 1) { limitU = RNDR_X; limitV = RNDR_Z; limitW = RNDR_Y; } // AXIS_Y
        else { limitU = RNDR_Y; limitV = RNDR_Z; limitW = RNDR_X; }                       // AXIS_X

        for (uint8_t u = 0; u < limitU; u++) {
            for (uint8_t v = 0; v < limitV; v++) {
                float fx = (float)u + uShift; 
                float fy = (float)v + vShift; 
                float dist = (shape == WAVE_RADIAL) ? sqrtf((fx * fx) + (fy * fy)) : fx;

                int w = (int)roundf(sineWaveHeight(dist, angleScale, phaseShift16, amplitude) + verticalShift);

                if (w >= 0 && w < limitW) {
                    uint8_t finalX, finalY, finalZ;
                    
                    if (orientation == 2) { finalX = u; finalY = v; finalZ = w; }
                    else if (orientation == 1) { finalX = u; finalY = w; finalZ = v; }
                    else { finalX = w; finalY = u; finalZ = v; }

                    setVoxel(finalX, finalY, finalZ, tex.getColor(finalX, finalY, finalZ));
                }
            }
        }
    }

    // ==========================================
    // THE 2026 SPLIT-CUBE: UNIVERSAL PUDDLE ENGINE
    // ==========================================
#ifdef TARGET_2026_CUBOID
    inline void drawSineWaveSplit2026(float passedAmplitude, int periodDegrees, uint16_t phaseBot, uint16_t phaseTop, uint8_t axisBot, uint8_t axisTop, bool invertBot, bool invertTop, const TextureState &tex) {
        float angleScale = (360.0f / (float)periodDegrees) * 4096.0f;
        uint8_t halfZ = RNDR_Z / 2;

        // A reusable lambda to calculate exact bounds and amplitudes per-axis
        auto drawHalf = [&](uint16_t phase, uint8_t axis, bool invert, uint8_t zOffset) {
            uint8_t limU, limV, limW;
            float cU, cV, cW;
            
            if (axis == 0) { // Oscillates along X (U=Y, V=Local Z, W=X)
                limU = RNDR_Y; limV = halfZ; limW = RNDR_X;
                cU = RNDR_CY - 0.5f; cV = (halfZ / 2.0f) - 0.5f; cW = RNDR_CX - 0.5f;
            } else if (axis == 1) { // Oscillates along Y (U=X, V=Local Z, W=Y)
                limU = RNDR_X; limV = halfZ; limW = RNDR_Y;
                cU = RNDR_CX - 0.5f; cV = (halfZ / 2.0f) - 0.5f; cW = RNDR_CY - 0.5f;
            } else { // Oscillates along Local Z (U=X, V=Y, W=Local Z)
                limU = RNDR_X; limV = RNDR_Y; limW = halfZ;
                cU = RNDR_CX - 0.5f; cV = RNDR_CY - 0.5f; cW = (halfZ / 2.0f) - 0.5f;
            }

            // Completely ignore the passed-in amplitude and calculate perfect edge-to-edge math
            float amp = cW;

            for (uint8_t u = 0; u < limU; u++) {
                for (uint8_t v = 0; v < limV; v++) {
                    float fu = (float)u - cU;
                    float fv = (float)v - cV;
                    float dist = sqrtf(fu*fu + fv*fv); 
                    
                    int16_t s = sin16((uint16_t)(dist * angleScale) - phase);
                    int w = (int)roundf(((amp * (float)s) / 32767.0f) + cW);
                    
                    if (invert) w = (limW - 1) - w; 

                    uint8_t x, y, z;
                    if (axis == 0) { x = w; y = u; z = v; }      
                    else if (axis == 1) { x = u; y = w; z = v; } 
                    else { x = u; y = v; z = w; }                   
                    
                    // Shift the local Z up to the physical Top half if required
                    z += zOffset; 
                    
                    // Final safety clamp before rendering
                    if (x < RNDR_X && y < RNDR_Y && z >= zOffset && z < zOffset + halfZ) {
                        setVoxel(x, y, z, tex.getColor(x, y, z));
                    }
                }
            }
        };

        drawHalf(phaseBot, axisBot, invertBot, 0);       // Draw Bottom
        drawHalf(phaseTop, axisTop, invertTop, halfZ);   // Draw Top
    }
#endif

}
