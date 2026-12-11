#pragma once
#include "SignatureAssets.h"
#include "CanertiaAssets.h"
// Startup "Lines" (V6.0.8, user-approved 2026-12; design/startup-ignition-2026-12-03, preview lines.py). The language
// of the approved V6.0.6 startup (white on black, balls with a ribbon, a laser tracing the logo outlines, white fill)
// with the user's idea of two lines that collide on the middle Torus:
//  - two balls with their lines run in from the left and the right (box coordinates: this face is the middle one of
//    the three Tori, so they cross the side faces first) and collide in the centre: a white star with a few sparks;
//  - two lasers leave the star: A traces OJM, B traces SYSTEMS; the logo fills white, a small "powered by CANertia"
//    appears under it, hold;
//  - the logo returns to its outline, the same two lasers run the outlines again and take them away, then fly to the
//    roof apex of the car and meet there (small star);
//  - they split into two balls that draw the car (front, rear), the laser adds the window and the side line, the wing
//    rises: the last frame is the first UI frame (the UI car in the UI stroke).
// Timing: the approved preview timeline (animation ms) played 1.25x faster, with the hold of the logo and the text
// stretched to 1.3 s; total 6.98 s. Every phase is a pure function of the elapsed time (geometry built once, no
// allocation), so any frame can be repainted rectangle by rectangle.
static constexpr uint16_t LOGO_WHITE=0xFFFF,LASER_LINE=0xDF3F,TITAN_WING=0x2ADF;
// The car ends exactly in the first UI frame: body alpha = UI dim 0.9, the UI white.
static constexpr uint16_t STARTUP_WHITE_UI=0xF79D;static constexpr uint8_t STARTUP_BODY_ALPHA=230;
// Timeline of the approved preview (animation ms).
static constexpr float ST_IN0=150,ST_HIT=1250,ST_FADE0=1300,ST_FADE1=1800,ST_LASER0=1350,ST_LASER1=2900,
 ST_FILL0=2800,ST_FILL1=3600,ST_TXT0=3700,ST_TXT1=4300,ST_UNFILL0=4800,ST_UNFILL1=5250,ST_ERASE0=5150,ST_ERASE1=6100,
 ST_HOP1=6450,ST_CAR0=6450,ST_CAR1=7250,ST_DET0=7000,ST_DET1=7600,ST_WING0=7140,ST_END=7600;
// Playback: 1.25x faster, the hold (TXT1..UNFILL0) stretched to 1300 ms.
static constexpr float ST_SPEED=1.25f,ST_HOLD_OUT=1300;
static constexpr uint32_t STARTUP_HOLD_AT=(uint32_t)(ST_TXT1/ST_SPEED),STARTUP_HOLD_END=STARTUP_HOLD_AT+(uint32_t)ST_HOLD_OUT;
static constexpr uint32_t STARTUP_CAR_AT=STARTUP_HOLD_END+(uint32_t)((ST_HOP1-ST_UNFILL0)/ST_SPEED);
static constexpr uint32_t startup_total_ms=STARTUP_HOLD_END+(uint32_t)((ST_END-ST_UNFILL0)/ST_SPEED);
static_assert(STARTUP_HOLD_AT==3440 && STARTUP_HOLD_END==4740 && STARTUP_CAR_AT==6060 && startup_total_ms==6980,"timeline");
// This face is the middle Torus of the box: the balls start 40 px outside the outer faces (560 px pitch).
static constexpr float ST_C=233,ST_BALL_FROM=833;
static float startup_anim(uint32_t e){
 if(e>=startup_total_ms)return ST_END;
 if(e<STARTUP_HOLD_AT)return e*ST_SPEED;
 if(e<STARTUP_HOLD_END)return ST_TXT1+(e-STARTUP_HOLD_AT)*((ST_UNFILL0-ST_TXT1)/ST_HOLD_OUT);
 return ST_UNFILL0+(e-STARTUP_HOLD_END)*ST_SPEED;
}
static float st_lin(float t,float a,float b){return t<=a?0.f:t>=b?1.f:(t-a)/(b-a);}
static float st_ease(float t,float a,float b){return smooth(st_lin(t,a,b));}
static float st_sine(float t,float a,float b){const float p=st_lin(t,a,b);return p<=0?0.f:p>=1?1.f:-(cosf(PI*p)-1)*.5f;}

// chunk: bounding boxes of 16 segments each, so a rectangle skips whole parts of a long polyline.
struct HaloTrack {ArtPoint *p;float *cum;uint16_t n;float total;HaloBox *chunk=nullptr;};
static constexpr uint16_t TRACK_CHUNK=16;
static ArtPoint halo_track_at(const HaloTrack &t,float d){
 if(d<=0)return t.p[0];
 if(d>=t.total)return t.p[t.n-1];
 uint16_t lo=1,hi=t.n-1;
 while(lo<hi){uint16_t mid=(lo+hi)/2;if(t.cum[mid]<d)lo=mid+1;else hi=mid;}
 const float seg=t.cum[lo]-t.cum[lo-1],f=seg>0?(d-t.cum[lo-1])/seg:0;
 return {t.p[lo-1].x+(t.p[lo].x-t.p[lo-1].x)*f,t.p[lo-1].y+(t.p[lo].y-t.p[lo-1].y)*f};
}
static void halo_chunks(HaloTrack &t,HaloBox *boxes){
 t.chunk=boxes;
 for(uint16_t c=0;c*TRACK_CHUNK+1<t.n;++c){HaloBox b;
  for(uint16_t i=c*TRACK_CHUNK;i<=min((uint16_t)(t.n-1),(uint16_t)(c*TRACK_CHUNK+TRACK_CHUNK));++i)b.add(t.p[i].x,t.p[i].y);
  boxes[c]=b;}
}
static void halo_measure(HaloTrack &t){t.cum[0]=0;for(uint16_t i=1;i<t.n;++i)t.cum[i]=t.cum[i-1]+hypotf(t.p[i].x-t.p[i-1].x,t.p[i].y-t.p[i-1].y);t.total=t.cum[t.n-1];}

// ---- geometry, built once ----
// The two laser routes: every contour of a laser in order, closed; the segment into a contour's first point is the
// jump from the previous contour (the laser glides over it, no line is drawn there).
static constexpr uint16_t LASER_POINTS=HALO_LASER_A_POINTS+HALO_LASER_B_POINTS;
static ArtPoint laser_pts[LASER_POINTS];static float laser_cum[LASER_POINTS];static uint8_t laser_jump[LASER_POINTS];
static HaloBox laser_boxes[LASER_POINTS/TRACK_CHUNK+4];
struct LaserTrack {HaloTrack t;const uint8_t *jump;};
static LaserTrack laser[2];
// The car: cumulative lengths of the six UI paths; the rear ball runs paths 1, 5, 4 in turn.
static constexpr int CAR_MAX_POINTS=81;
static float car_cum[6][CAR_MAX_POINTS];static float car_len[6];
static constexpr uint8_t CAR_REAR[3]={1,5,4};static float car_gap[2],car_rear_total=0;
static bool startup_ready=false;
static void startup_prepare(){
 if(startup_ready)return;
 uint16_t o=0,boxes=0;
 for(uint8_t k=0;k<2;++k){
  const uint16_t first=o;const uint8_t c0=k?HALO_LASER_A_CONTOURS:0,c1=k?HALO_CONTOUR_COUNT:HALO_LASER_A_CONTOURS;
  for(uint8_t i=c0;i<c1;++i){const auto &c=HALO_CONTOURS[i];
   for(uint16_t j=0;j<c.count;++j){laser_pts[o]={c.points[j].x,c.points[j].y};laser_jump[o]=(j==0 && o>first);++o;}}
  laser[k].t={laser_pts+first,laser_cum+first,(uint16_t)(o-first),0};laser[k].jump=laser_jump+first;
  halo_measure(laser[k].t);halo_chunks(laser[k].t,laser_boxes+boxes);boxes+=(laser[k].t.n+TRACK_CHUNK-2)/TRACK_CHUNK;
 }
 for(int i=0;i<6;++i){const auto &p=ART_PATHS[i];car_cum[i][0]=0;
  for(int k=1;k<p.count && k<CAR_MAX_POINTS;++k)car_cum[i][k]=car_cum[i][k-1]+hypotf(p.points[k].x-p.points[k-1].x,p.points[k].y-p.points[k-1].y);
  car_len[i]=car_cum[i][p.count-1];}
 car_rear_total=car_len[CAR_REAR[0]];
 for(int g=0;g<2;++g){const auto &a=ART_PATHS[CAR_REAR[g]],&b=ART_PATHS[CAR_REAR[g+1]];
  car_gap[g]=hypotf(b.points[0].x-a.points[a.count-1].x,b.points[0].y-a.points[a.count-1].y);car_rear_total+=car_gap[g]+car_len[CAR_REAR[g+1]];}
 startup_ready=true;
}
static uint8_t startup_stage(uint32_t e){return e<STARTUP_HOLD_AT?0:e<STARTUP_HOLD_END?1:e<STARTUP_CAR_AT?2:3;}

// ---- primitives ----
// A straight stroke from (x0,y0) to (x1,y1) whose half width and opacity change linearly from the start to the end
// (antialiased across): the ribbon behind a ball, the rays of the stars.
static void HALO_HOT halo_wedge(float x0,float y0,float x1,float y1,float w0,float w1,float a0,float a1,uint16_t color){
 const float dx=x1-x0,dy=y1-y0,l2=dx*dx+dy*dy;if(l2<1e-4f || (a0<=0 && a1<=0))return;
 const float inv=1/l2,len=sqrtf(l2),nx=-dy/len,ny=dx/len,wm=max(w0,w1)+1;
 int bx0=(int)floorf(min(x0,x1)-wm),by0=(int)floorf(min(y0,y1)-wm),bx1=(int)ceilf(max(x0,x1)+wm),by1=(int)ceilf(max(y0,y1)+wm);
 if(!clip_box(bx0,by0,bx1,by1))return;
 for(int y=by0;y<=by1;++y){uint16_t *row=halo_row(y);const float py=y+.5f-y0;
  for(int x=bx0;x<=bx1;++x){const float px=x+.5f-x0,t=(px*dx+py*dy)*inv;if(t<0 || t>1)continue;
   const float cover=w0+(w1-w0)*t+.5f-fabsf(px*nx+py*ny);if(cover<=0)continue;
   const float a=(a0+(a1-a0)*t)*min(1.f,cover);const uint8_t a8=(uint8_t)(a*255+.5f);if(!a8)continue;
   HALO_COUNT(6);halo_put(row,x,color,a8);}}
}
// White ball with a tapering ribbon behind it (ux,uy = unit direction of motion).
static void halo_comet(float x,float y,float ux,float uy,float len,float v){
 if(v<=0)return;
 if(clip_hits(min(x,x-ux*len)-6,min(y,y-uy*len)-6,max(x,x-ux*len)+6,max(y,y-uy*len)+6))
  halo_wedge(x,y,x-ux*len,y-uy*len,3.2f,0,230/255.f*v,0,LOGO_WHITE);
 art_dot(g_frame,x,y,4.2f,LOGO_WHITE,alpha8(v));
}
// A star: rays fading from the centre to their ends, a white core.
struct StarRay {float ux,uy,len;};
static void halo_star(float cx,float cy,const StarRay *rays,int count,float half,float v,float core){
 if(v<=0)return;
 for(int i=0;i<count;++i){const float dx=rays[i].ux*rays[i].len*v,dy=rays[i].uy*rays[i].len*v;
  if(!clip_hits(cx-fabsf(dx)-2,cy-fabsf(dy)-2,cx+fabsf(dx)+2,cy+fabsf(dy)+2))continue;
  halo_wedge(cx,cy,cx+dx,cy+dy,half,half,v,0,LOGO_WHITE);halo_wedge(cx,cy,cx-dx,cy-dy,half,half,v,0,LOGO_WHITE);}
 art_dot(g_frame,cx,cy,core,LOGO_WHITE,alpha8(v));
}
static constexpr float ST_R2=.70710678f;
static constexpr StarRay HIT_RAYS[4]={{1,0,80},{0,1,30},{ST_R2,ST_R2,10},{-ST_R2,ST_R2,10}},APEX_RAYS[2]={{1,0,44},{0,1,18}};
// Polyline of a laser between two lengths (the jumps between contours are not drawn).
static void HALO_HOT laser_outline(const LaserTrack &l,float lo,float hi,uint8_t alpha){
 const HaloTrack &t=l.t;if(!alpha || hi<=lo)return;
 for(uint16_t c=0;c*TRACK_CHUNK+1<t.n;++c){
  const uint16_t first=c*TRACK_CHUNK+1,last=min((uint16_t)(t.n-1),(uint16_t)(c*TRACK_CHUNK+TRACK_CHUNK));
  if(t.cum[first-1]>=hi)break;
  if(t.cum[last]<=lo)continue;
  const auto &b=t.chunk[c];if(!clip_hits(b.x0-3,b.y0-3,b.x1+3,b.y1+3))continue;
  for(uint16_t i=first;i<=last;++i){
   const float s0=t.cum[i-1],s1=t.cum[i];
   if(s0>=hi)break;
   if(s1<=lo || l.jump[i] || s1<=s0)continue;
   const ArtPoint p0=t.p[i-1],p1=t.p[i];ArtPoint a=p0,b=p1;
   if(s0<lo){const float f=(lo-s0)/(s1-s0);a={p0.x+(p1.x-p0.x)*f,p0.y+(p1.y-p0.y)*f};}
   if(s1>hi){const float f=(hi-s0)/(s1-s0);b={p0.x+(p1.x-p0.x)*f,p0.y+(p1.y-p0.y)*f};}
   art_line(g_frame,a.x,a.y,b.x,b.y,.5f,LASER_LINE,alpha);
  }
 }
}
// Ink is stored row by row, sorted by x: per row only the run inside the clip is visited (binary search).
static size_t logo_ink_at(size_t lo,size_t hi,uint16_t offset){
 while(lo<hi){size_t mid=(lo+hi)/2;SignatureInkPixel px;memcpy_P(&px,SIGNATURE_INK+mid,sizeof(px));if(px.offset<offset)lo=mid+1;else hi=mid;}
 return lo;
}
static void HALO_HOT logo_draw(uint8_t alpha){
 if(!alpha)return;
 const int row0=clamp_i32(art_clip.y-SIGNATURE_Y,0,SIGNATURE_H),row1=clamp_i32(art_clip.y+art_clip.h-SIGNATURE_Y,0,SIGNATURE_H);
 const int x0=clamp_i32(art_clip.x-SIGNATURE_X,0,SIGNATURE_W),x1=clamp_i32(art_clip.x+art_clip.w-SIGNATURE_X,0,SIGNATURE_W);
 if(x1<=x0)return;
 for(int row=row0;row<row1;++row){
  const size_t first=pgm_read_word(SIGNATURE_ROW_START+row),last=pgm_read_word(SIGNATURE_ROW_START+row+1);
  const uint16_t base=row*SIGNATURE_W;uint16_t *line=halo_row(SIGNATURE_Y+row);
  for(size_t i=logo_ink_at(first,last,base+x0);i<last;++i){SignatureInkPixel px;memcpy_P(&px,SIGNATURE_INK+i,sizeof(px));
   HALO_COUNT(5);const int x=px.offset-base;if(x>=x1)break;
   halo_put(line,SIGNATURE_X+x,LOGO_WHITE,halo_mul(px.alpha,alpha));}
 }
}
static void HALO_HOT canertia_draw(uint8_t alpha){
 if(!alpha)return;
 int x0=CANERTIA_X,y0=CANERTIA_Y,x1=CANERTIA_X+CANERTIA_W-1,y1=CANERTIA_Y+CANERTIA_H-1;
 if(!clip_box(x0,y0,x1,y1))return;
 for(int y=y0;y<=y1;++y){uint16_t *row=halo_row(y);const uint8_t *src=CANERTIA_MASK+(size_t)(y-CANERTIA_Y)*CANERTIA_W;
  for(int x=x0;x<=x1;++x){const uint8_t m=pgm_read_byte(src+x-CANERTIA_X);if(m){HALO_COUNT(5);halo_put(row,x,LOGO_WHITE,halo_mul(m,alpha));}}}
}
// One of the six UI car paths up to a length, in the UI stroke: a finished path equals the UI body pixel for pixel.
static void HALO_HOT car_path(int index,float len){
 if(len<=0)return;
 const auto &p=ART_PATHS[index];const float *cum=car_cum[index];const HaloBox *boxes=art_chunks(index);
 for(int c=0;c*ART_CHUNK<p.count-1;++c){
  if(cum[c*ART_CHUNK]>=len)break;
  const auto &bx=boxes[c];if(!clip_hits(bx.x0-3,bx.y0-3,bx.x1+3,bx.y1+3))continue;
  for(int i=c*ART_CHUNK;i<min((int)p.count-1,c*ART_CHUNK+ART_CHUNK);++i){
   if(cum[i]>=len)break;
   auto a=p.points[i],b=p.points[i+1];
   if(cum[i+1]>len){const float f=(len-cum[i])/(cum[i+1]-cum[i]);b={a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};}
   art_line(g_frame,a.x,a.y,b.x,b.y,.85f,WHITE,STARTUP_BODY_ALPHA);
  }
 }
}
static ArtPoint car_point(int index,float d,ArtPoint *dir=nullptr){
 const auto &p=ART_PATHS[index];const float *cum=car_cum[index];
 int i=1;while(i<p.count-1 && cum[i]<d)++i;
 const auto a=p.points[i-1],b=p.points[i];const float seg=cum[i]-cum[i-1],f=seg>0?clamp_float((d-cum[i-1])/seg,0,1):0;
 if(dir){const float l=max(1e-4f,seg);*dir={(b.x-a.x)/l,(b.y-a.y)/l};}
 return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};
}

// The Active Aero wing: a flush airfoil that is part of the deck line (white edges, blue fill), lifting around
// its leading edge at 392,232 (model space, mapped by scale s and offset ox,oy). Shared by the startup and the UI.
static void halo_wing(float s,float ox,float oy,float deg,float alpha,float zoom){
 if(alpha<=0.002f)return;
 const float A=deg*HALO_DEG+atan2f(1,18.6f),ch=hypotf(18.6f,1),dx=cosf(A),dy=-sinf(A),nx=sinf(A),ny=cosf(A);
 ArtPoint upper[17],lower[17],poly[34];
 for(int i=0;i<=16;++i){const float u=i/16.f,th=2.3f*powf(max(0.f,sinf(PI*min(1.f,u*1.08f))),.75f)*(1-.55f*u);
  const float x=392+u*ch*dx,y=232+u*ch*dy;upper[i]={x*s+ox,y*s+oy};lower[i]={(x+th*nx)*s+ox,(y+th*ny)*s+oy};}
 for(int i=0;i<17;++i){poly[i]=upper[i];poly[33-i]=lower[i];}
 fill_polygon_aa(g_frame,poly,34,TITAN_WING,alpha8(.9f*alpha));
 for(int i=1;i<17;++i)art_line(g_frame,upper[i-1].x,upper[i-1].y,upper[i].x,upper[i].y,.85f,STARTUP_WHITE_UI,alpha8(218/255.f*alpha));
 const float la=.55f*alpha*min(1.f,deg/4+zoom);
 if(la>0)for(int i=1;i<17;++i)art_line(g_frame,lower[i-1].x,lower[i-1].y,lower[i].x,lower[i].y,.55f,STARTUP_WHITE_UI,alpha8(la));
}
static float startup_wing_target();  // the selected Aero wing angle (from the UI), so the car hands over seamlessly
static float startup_wing_alpha(float t){return t>ST_WING0?smooth((t-ST_WING0)/120.f):0;}
static float startup_wing_angle(float t){const float u=clamp_float((t-ST_WING0)/460.f,0,1),q=u-1;return startup_wing_target()*(1+1.6f*q*q*q+.6f*q*q);}

// ---- the scene as a pure function of the animation time t ----
static float st_ball_x(int k,float t){const float from=k?ST_C+ST_BALL_FROM:ST_C-ST_BALL_FROM;return from+(ST_C-from)*st_lin(t,ST_IN0,ST_HIT);}
static float st_line_alpha(float t){return t>=ST_IN0 && t<ST_FADE1?200/255.f*(1-st_ease(t,ST_FADE0,ST_FADE1)):0;}
static float laser_head_s(int k,float t){
 if(t>=ST_LASER1)return laser[k].t.total;
 float p=st_lin(t,ST_LASER0,ST_LASER1);if(p>.9f)p=.9f+.1f*sinf((p-.9f)/.1f*PI*.5f);  // gentle arrival
 return laser[k].t.total*p;
}
static float laser_erase_s(int k,float t){return t<ST_ERASE0?0.f:laser[k].t.total*st_sine(t,ST_ERASE0,ST_ERASE1);}
// Outline opacity: dissolves into the fill, returns when the fill goes.
static float st_outline_alpha(float t){return t<ST_UNFILL0?1-st_ease(t,ST_FILL0,ST_FILL1):st_ease(t,ST_UNFILL0,ST_UNFILL1);}
static float st_fill(float t){return st_ease(t,ST_FILL0,ST_FILL1)*(1-st_ease(t,ST_UNFILL0,ST_UNFILL1));}
static float st_text(float t){return .82f*st_ease(t,ST_TXT0,ST_TXT1)*(1-st_ease(t,ST_UNFILL0,ST_UNFILL0+300));}
struct LaserRange {float lo,hi;};
static LaserRange laser_range(int k,float t){
 if(t<ST_LASER0)return {0,0};
 if(t>=ST_ERASE1)return {laser[k].t.total,laser[k].t.total};  // all taken away (an empty range at the end)
 return {laser_erase_s(k,t),laser_head_s(k,t)};
}
// What moves at the head of a laser (and before it, of its ball): kind 1 = ball with a ribbon, 2 = laser dot with
// sparks, 3 = small laser dot with sparks (car details).
struct StHead {uint8_t kind=0;float x=0,y=0,ux=1,uy=0,len=0,v=1,spin=0;};
static StHead st_unit(StHead h,float dx,float dy){const float l=hypotf(dx,dy);if(l>1e-4f){h.ux=dx/l;h.uy=dy/l;}else{h.ux=0;h.uy=-1;}return h;}
static StHead laser_head(int k,float t){
 StHead h;
 if(t>=ST_IN0 && t<ST_HIT){h.kind=1;h.x=st_ball_x(k,t);h.y=ST_C;h.ux=k?-1:1;h.uy=0;h.len=70;return h;}
 const HaloTrack &tr=laser[k].t;
 if(t>=ST_HIT && t<ST_LASER0){const ArtPoint p=tr.p[0];const float q=st_sine(t,ST_HIT,ST_LASER0);
  h=st_unit(h,p.x-ST_C+.01f,p.y-ST_C);h.kind=1;h.x=ST_C+(p.x-ST_C)*q;h.y=ST_C+(p.y-ST_C)*q;h.len=26;return h;}
 float s=-1;
 if(t>=ST_LASER0 && t<ST_LASER1)s=laser_head_s(k,t);
 else if(t>=ST_ERASE0 && t<ST_ERASE1)s=laser_erase_s(k,t);
 if(s>=0 && s<tr.total-.5f){const ArtPoint p=halo_track_at(tr,s);h.kind=2;h.x=p.x;h.y=p.y;h.spin=k?2.f:0.f;return h;}
 if(t>=ST_ERASE1 && t<ST_HOP1){  // fly to the roof apex
  const ArtPoint e=tr.p[tr.n-1],a=ART_PATHS[0].points[0];const float q=st_sine(t,ST_ERASE1,ST_HOP1);
  h=st_unit(h,a.x-e.x,-2*(e.y-a.y)*(1-q));if(h.ux==0 && h.uy==-1)h=st_unit(h,a.x-e.x,a.y-e.y);
  h.kind=1;h.x=e.x+(a.x-e.x)*q;h.y=a.y+(e.y-a.y)*(1-q)*(1-q);h.len=30;return h;}
 return h;
}
static float st_car_k(float t){
 if(t>=ST_CAR1)return 1;
 float k=st_lin(t,ST_CAR0,ST_CAR1);if(k>.85f)k=.85f+.15f*sinf((k-.85f)/.15f*PI*.5f);return k;
}
// Lengths of the six car paths at time t, and the heads drawing them (front, rear balls; window, side dots).
struct CarState {float len[6];StHead head[4];};
static CarState car_state(float t){
 CarState c;for(auto &l:c.len)l=0;
 if(t<ST_CAR0)return c;
 const float k=st_car_k(t),kd=st_sine(t,ST_DET0,ST_DET1);
 c.len[0]=k>=1?car_len[0]:k*car_len[0];
 if(k>0 && k<1){StHead &h=c.head[0];ArtPoint d;const ArtPoint p=car_point(0,c.len[0],&d);h.kind=1;h.x=p.x;h.y=p.y;h.ux=d.x;h.uy=d.y;h.len=22;}
 // The rear ball runs paths 1, 5, 4 and glides over the small gaps between them.
 float d=k>=1?car_rear_total:k*car_rear_total;bool placed=k<=0 || k>=1;
 for(int g=0;g<3;++g){const int i=CAR_REAR[g];
  if(placed && k<1 && c.head[1].kind){c.len[i]=0;continue;}
  if(!placed && d<car_len[i]){c.len[i]=max(0.f,d);StHead &h=c.head[1];ArtPoint dir;const ArtPoint p=car_point(i,c.len[i],&dir);
   h.kind=1;h.len=22;h.x=p.x;h.y=p.y;h.ux=dir.x;h.uy=dir.y;placed=true;continue;}
  c.len[i]=k>0?car_len[i]:0;d-=car_len[i];
  if(g<2 && !placed && d<car_gap[g]){const auto &a=ART_PATHS[i],&b=ART_PATHS[CAR_REAR[g+1]];const ArtPoint e=a.points[a.count-1],s=b.points[0];
   StHead &h=c.head[1];h=st_unit(h,s.x-e.x,s.y-e.y);h.kind=1;h.len=22;const float f=d/max(1e-4f,car_gap[g]);h.x=e.x+(s.x-e.x)*f;h.y=e.y+(s.y-e.y)*f;placed=true;continue;}
  if(g<2)d-=car_gap[g];
 }
 for(int j=0;j<2;++j){const int i=2+j;c.len[i]=kd>=1?car_len[i]:kd*car_len[i];
  if(kd>0 && kd<1){StHead &h=c.head[2+j];const ArtPoint p=car_point(i,c.len[i]);h.kind=3;h.x=p.x;h.y=p.y;}}
 return c;
}
static void head_draw(const StHead &h,float t){
 if(h.kind==1){halo_comet(h.x,h.y,h.ux,h.uy,h.len,h.v);return;}
 if(h.kind<2)return;
 if(!clip_hits(h.x-15,h.y-15,h.x+15,h.y+15))return;
 const bool big=h.kind==2;
 art_dot(g_frame,h.x,h.y,big?2.6f:2.2f,LOGO_WHITE,255);
 for(int n=0;n<(big?5:4);++n){
  const float a=fmodf(t*.013f+n*(big?1.7f:1.6f)+h.spin,6.28f),r=big?3+fmodf(t*.05f+n*3,9.f):2.5f+fmodf(t*.05f+n*3,7.f);
  art_dot(g_frame,h.x+cosf(a)*r,h.y+sinf(a)*r,big?.9f:.8f,LOGO_WHITE,alpha8(big?200/255.f*(1-r/12):190/255.f*(1-r/10)));}
}
static HaloBox head_box(const StHead &h){
 HaloBox b;if(!h.kind)return b;
 if(h.kind==1){b.add(h.x,h.y,6);b.add(h.x-h.ux*h.len,h.y-h.uy*h.len,2);}else b.add(h.x,h.y,h.kind==2?14:12);
 return b;
}
static uint32_t head_sig(const StHead &h,float t){HaloSig s;s.add(h.kind);s.addf(h.x);s.addf(h.y);s.addf(h.ux);s.addf(h.uy);s.addf(h.len);s.addf(h.v);if(h.kind>1)s.addf(t);return s.h;}
static float st_hit_v(float t){return t>=ST_HIT && t<ST_HIT+600?expf(-(t-ST_HIT)/180):0;}
static ArtPoint st_spark(int i,float t,float &alpha){
 const float a=(i*36+18)*HALO_DEG,s=(t-ST_HIT)*(.16f+.05f*(i%3));alpha=st_hit_v(t)*(1-(t-ST_HIT)/600);
 return {ST_C+cosf(a)*s,ST_C+sinf(a)*s*.7f};
}
static float st_apex_v(float t){return t>=ST_HOP1-20 && t<ST_HOP1+380?smooth((t-ST_HOP1+20)/20)*expf(-max(0.f,t-ST_HOP1)/130):0;}

static void render_startup_scene(uint32_t e){
 startup_prepare();
 const float t=startup_anim(e);
 // 1 the two balls and their lines, the collision star
 const float la=st_line_alpha(t);
 for(int k=0;k<2;++k){
  if(la>0){const float x=st_ball_x(k,t),from=k?LCD_W+4.f:-4.f;if(k?x<from:x>from)art_line(g_frame,from,ST_C,x,ST_C,.55f,LOGO_WHITE,alpha8(la));}
  if(t<ST_HIT)head_draw(laser_head(k,t),t);
 }
 const float hv=st_hit_v(t);
 if(hv>0){halo_star(ST_C,ST_C,HIT_RAYS,4,.55f,hv,3.6f*hv+.4f);
  for(int i=0;i<10;++i){float a;const ArtPoint p=st_spark(i,t,a);if(a>0)art_dot(g_frame,p.x,p.y,1.3f,LOGO_WHITE,alpha8(a));}}
 // 2 the lasers: outline (until it dissolves into the fill / after it returns), head
 const uint8_t oa=alpha8(st_outline_alpha(t));
 for(int k=0;k<2;++k){
  if(t>=ST_HIT){const auto r=laser_range(k,t);laser_outline(laser[k],r.lo,r.hi,oa);head_draw(laser_head(k,t),t);}
 }
 // 3 the white logo and "powered by CANertia"
 logo_draw(alpha8(st_fill(t)));
 canertia_draw(alpha8(st_text(t)));
 // 4 the apex star, the car drawn by the balls and the laser, the wing
 const float av=st_apex_v(t);if(av>0)halo_star(ART_PATHS[0].points[0].x,ART_PATHS[0].points[0].y,APEX_RAYS,2,.5f,av,3*av+.3f);
 if(t>=ST_CAR0){const auto c=car_state(t);
  for(int i=0;i<6;++i)car_path(i,c.len[i]);
  halo_wing(1,0,0,startup_wing_angle(t),startup_wing_alpha(t),0);
  for(const auto &h:c.head)head_draw(h,t);}
}

// ---- damage: only what changed since the previous startup frame ----
// Every item is a pure function of time: growing lines are damaged between the previous and the current length,
// moving items through their slots (old and new box). A stall that jumps over phases is covered the same way.
static uint32_t startup_previous=UINT32_MAX;
static DamageSlot startup_slots[24];
static void dirty_box(const HaloBox &b){
 if(b.empty())return;
 dirty((int16_t)floorf(b.x0),(int16_t)floorf(b.y0),(int16_t)(ceilf(b.x1)-floorf(b.x0))+1,(int16_t)(ceilf(b.y1)-floorf(b.y0))+1);
}
static void laser_dirty(const LaserTrack &l,float a,float b){
 if(b<=a)return;
 const HaloTrack &t=l.t;HaloBox box;const ArtPoint pa=halo_track_at(t,a),pb=halo_track_at(t,b);
 box.add(pa.x,pa.y,2.5f);box.add(pb.x,pb.y,2.5f);
 for(uint16_t i=0;i<t.n;++i)if(t.cum[i]>a && t.cum[i]<b)box.add(t.p[i].x,t.p[i].y,2.5f);
 dirty_box(box);
}
static void car_dirty(int index,float a,float b){
 if(b<=a)return;
 const auto &p=ART_PATHS[index];HaloBox box;const ArtPoint pa=car_point(index,a),pb=car_point(index,b);
 box.add(pa.x,pa.y,4);box.add(pb.x,pb.y,4);
 for(int i=0;i<p.count;++i)if(car_cum[index][i]>a && car_cum[index][i]<b)box.add(p.points[i].x,p.points[i].y,4);
 dirty_box(box);
}
static void startup_mark_damage(uint32_t e){
 startup_prepare();
 uint32_t before=startup_previous;
 if(startup_previous==UINT32_MAX || e<startup_previous){
  // First frame: the panel is black (= the scene at 0 ms). A restarted startup (tests) clears all.
  if(startup_previous!=UINT32_MAX)dirty(0,0,LCD_W,LCD_H);
  for(auto &s:startup_slots)s=DamageSlot{};before=0;
 }
 const float t=startup_anim(e),tp=startup_anim(before);
 // Lines of the balls (the whole line: a few rows), the heads of both lasers.
 const float la=st_line_alpha(t);
 for(int k=0;k<2;++k){HaloBox b;HaloSig s;const float x=st_ball_x(k,t),from=k?LCD_W+4.f:-4.f;const bool on=la>0 && (k?x<from:x>from);
  if(on){b.add(from,ST_C,2);b.add(x,ST_C,2);s.addf(x);s.addf(la);}
  damage_item(startup_slots[k],on,b,s.h);
  const StHead h=laser_head(k,t);damage_item(startup_slots[2+k],h.kind!=0,head_box(h),head_sig(h,t));}
 // Collision star and its sparks.
 {const float v=st_hit_v(t);HaloBox b;HaloSig s;s.addf(v);
  if(v>0){b.add(ST_C-80*v,ST_C-30*v,2);b.add(ST_C+80*v,ST_C+30*v,2);b.add(ST_C,ST_C,3.6f*v+2.4f);}
  damage_item(startup_slots[4],v>0,b,s.h);
  for(int i=0;i<10;++i){float a;const ArtPoint p=st_spark(i,t,a);const bool on=v>0 && alpha8(a)>0;HaloBox sb;HaloSig ss;
   if(on){sb.add(p.x,p.y,3);ss.addf(p.x);ss.addf(p.y);ss.addf(a);}
   damage_item(startup_slots[5+i],on,sb,ss.h);}}
 // Logo area: a change of the fill or of the outline opacity repaints the logo; else only the outline that grew or
 // was taken away (between the previous and the current ends of each laser's visible range).
 const float fill=st_fill(t),fill_p=st_fill(tp);const uint8_t oa=alpha8(st_outline_alpha(t)),oa_p=alpha8(st_outline_alpha(tp));
 if(alpha8(fill)!=alpha8(fill_p) || oa!=oa_p){HaloBox lb;lb.add(SIGNATURE_X,SIGNATURE_Y,3);lb.add(SIGNATURE_X+SIGNATURE_W,SIGNATURE_Y+SIGNATURE_H,3);dirty_box(lb);}
 else if(oa)for(int k=0;k<2;++k){const auto r=laser_range(k,t),rp=laser_range(k,tp);
  laser_dirty(laser[k],min(r.lo,rp.lo),max(r.lo,rp.lo));laser_dirty(laser[k],min(r.hi,rp.hi),max(r.hi,rp.hi));}
 {const float a=st_text(t);HaloBox b;HaloSig s;s.add(alpha8(a));
  if(a>0){b.add(CANERTIA_X,CANERTIA_Y);b.add(CANERTIA_X+CANERTIA_W,CANERTIA_Y+CANERTIA_H);}
  damage_item(startup_slots[15],alpha8(a)>0,b,s.h);}
 // Apex star.
 {const float v=st_apex_v(t);const auto &a=ART_PATHS[0].points[0];HaloBox b;HaloSig s;s.addf(v);
  if(v>0){b.add(a.x-44*v,a.y-18*v,2);b.add(a.x+44*v,a.y+18*v,2);b.add(a.x,a.y,3*v+2.3f);}
  damage_item(startup_slots[16],v>0,b,s.h);}
 // The car: each path between its previous and current length; the heads; the wing.
 const CarState c=car_state(t),cp=car_state(tp);
 for(int i=0;i<6;++i)car_dirty(i,min(c.len[i],cp.len[i]),max(c.len[i],cp.len[i]));
 for(int j=0;j<4;++j)damage_item(startup_slots[17+j],c.head[j].kind!=0,head_box(c.head[j]),head_sig(c.head[j],t));
 {const float a=t>=ST_CAR0?startup_wing_alpha(t):0;HaloSig s;s.addf(a);s.addf(startup_wing_angle(t));HaloBox b;b.add(387,203);b.add(419,239);
  damage_item(startup_slots[21],a>0,b,s.h);}
 startup_previous=e;
}
