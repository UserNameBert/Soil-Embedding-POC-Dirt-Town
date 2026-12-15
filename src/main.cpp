#include <windows.h>
#include <cstring>
#include <cstddef>
#include <cmath>
#include <atomic>
#include <cstdint>
#include "modloader.h"
namespace {
constexpr char id[]="bert_pipe066";
const MLApi* api;
struct Text {const char* data; uint64_t size;};
template<size_t N> bool equals(const Text* t,const char (&s)[N]){
 return t && t->data && t->size==N-1 && !memcmp(t->data,s,N-1);
}
struct Size {const char* key;float w,h,mass,length;};
constexpr Size sizes[]={{"bert_rc066",.61886f,.61886f,3500,3},{"bert_rd066",.61886f,.61886f,7000,6}};
int indexOf(const char* key,size_t n){
 if(key && n==10)for(int i=0;i<2;i++)if(!memcmp(key,sizes[i].key,10))return i;
 return -1;
}
int variant(const char* n,size_t size){
 if(!n || size>=32)return -1;
 if(size==7 && (!memcmp(n,"bert066",7)||!memcmp(n,"wall066",7)))return 0;
 if(size<20 || memcmp(n,"delivered_",10))return -1;
 if(size>20){
    size_t j=20+(n[20]=='_');
    if(j==size)return -1;
    for(;j<size;j++)if(n[j]<'0'||n[j]>'9')return -1;
 }
 return indexOf(n+10,10);
}
bool selectedName(const char* n,size_t size){return variant(n,size)>=0;}
bool block(uintptr_t m,char (&n)[32]){
 int len=api->MachineName(m,n,sizeof n);
 return len>0 && selectedName(n,len);
}
using Make=uintptr_t(*)(uintptr_t,const Text*,Text*,void*);
using Lookup=const void*(*)(uintptr_t,int);
Make makePipe;
Lookup lookup;
bool ready=false;
std::atomic<bool> armed{false};
using Cut=bool(*)(uintptr_t,float,float,float,float,float,float*,float*);
Cut nativeCut;
// Clip the six transformed faces against a vertical terrain cell.
struct Point { double v[3]; };
bool interval(const float* axes,double dx,double dz,double radius,double half,double& lo,double& hi,double width=0,double span=1.5){
 Point corners[8]{};
 for(int a=0;a<3;a++)for(int b=0;b<=a;b++){
    double dot=0;
    for(int q=0;q<3;q++)dot+=axes[4*a+q]*axes[4*b+q];
    if(!(fabs(dot-(a==b?1.:0.))<.002))return false;
 }
 for(int i=0;i<8;i++)for(int a=0;a<3;a++)for(int q=0;q<3;q++)
    corners[i].v[q]+=axes[4*a+q]*((i>>a)&1?1.:-1.)*(a==2?span:(a==0 && width>0?width:radius));
 lo=10;hi=-10;
 for(int f=0;f<6;f++){
    int base=(f%2)<<(f/2),u=1<<((f/2+1)%3),v=1<<((f/2+2)%3);
    Point poly[2][12]{};int n=4;
    poly[0][0]=corners[base];poly[0][1]=corners[base|u];
    poly[0][2]=corners[base|u|v];poly[0][3]=corners[base|v];
    for(int k=0;k<4 && n;k++){
       auto in=poly[k%2],out=poly[1-k%2];
       int axis=k<2?0:2,sign=k%2?1:-1,count=0;
       double centre=axis?dz:dx;
       for(int i=0;i<n;i++){
          Point a=in[i],b=in[(i+1)%n];
          double da=sign*(a.v[axis]-centre)-half,db=sign*(b.v[axis]-centre)-half;
          if(da<=0)out[count++]=a;
          if((da<0 && db>0)||(da>0 && db<0)){
             for(int q=0;q<3;q++)out[count].v[q]=a.v[q]+(b.v[q]-a.v[q])*(da/(da-db));
             count++;
          }
       }
       n=count;
    }
    for(int i=0;i<n;i++){double y=poly[0][i].v[1];if(y<lo)lo=y;if(y>hi)hi=y;}
 }
 return hi>lo+1e-6;
}
bool flatCut(uintptr_t pose,float len,float radius,float x,float z,float half,float* low,float* high){
 bool hit=nativeCut(pose,len,radius,x,z,half,low,high);
 if(!hit || !armed.load(std::memory_order_relaxed) || (len!=3.f && len!=6.f) || !low || !high ||
    !(radius>.49f && radius<2.01f) || half!=.125f || pose<0x1380)return hit;
 // Preserve the original footprint. Use full rotation for both blocks.
 double xyz[3];
 memcpy(xyz,(const void*)(pose+0x40),sizeof xyz);

 double dx=x-xyz[0],dz=z-xyz[2];
 char name[32]{};
 if(!block(pose-0x1380,name) ||
    api->Session(nullptr)!=0)return hit;
 {
   float axes[12];memcpy(axes,(const void*)pose,sizeof axes);
   double lower,upper;
   auto v=variant(name,strlen(name));
   if(v<0 || sizes[v].length!=len || fabs(sizes[v].h-radius)>.001f)return hit;
   if(!interval(axes,dx,dz,radius,half,lower,upper,sizes[v].w,len*.5))return hit;
   *low=float(xyz[1]+lower);*high=float(xyz[1]+upper);
   static std::atomic_flag level=ATOMIC_FLAG_INIT,tilt=ATOMIC_FLAG_INIT;
   bool tilted=fabs(axes[9])>.001 || fabs(axes[1])>.001;
   if(!(tilted?tilt:level).test_and_set())api->Log(id,"066 box terrain tilted=%d low %.4f high %.4f",int(tilted),*low,*high);
   return hit;
 }
}
// Each invocation borrows a private draw description. No site or physics writes.
struct Parts {int mesh,socket,barrel,end;float socketLen,barrelLen,endLen,height;};
static_assert(sizeof(Parts)==32);
using Draw=void(*)(const float*,const Parts*,void*,void*,void*,uintptr_t,void*,unsigned char,float);
Draw nativeDraw;
void draw(const float* specData,const Parts* src,void* mesh,void* a,void* b,uintptr_t pose,void* list,unsigned char flags,float wear){
 Parts local;
 char name[32]{};
 if(armed.load(std::memory_order_relaxed) && specData && src && pose>=0x1380 &&
    (specData[0]==3.f || specData[0]==6.f) && specData[1]>.8f && specData[1]<3.5f &&
    block(pose-0x1380,name) &&
    api->Session(nullptr)==0){
   static std::atomic_flag first=ATOMIC_FLAG_INIT;
   bool ok=src->socket==0 && src->barrel==1 && src->end==2;
   if(!first.test_and_set())api->Log(id,"066 draw parts %d %d %d height %.4f selected %d",src->socket,src->barrel,src->end,src->height,int(ok));
   if(ok){
     local=*src;
     local.socket=local.end=-1; // no draw ranges with these identifiers
     local.barrel=3+variant(name,strlen(name));
     local.socketLen=local.endLen=0;
     local.barrelLen=specData[0]*.4f/specData[1];
     local.height=.48256f;
     // Preserve the original vertex colours with a neutral multiplier.
     static float neutral[4]={1.f,1.f,1.f,1.f};
     static float amber[4]={1.f,.60f,.18f,1.f};
     a=b=!strcmp(name,"bert066")?amber:neutral;
     src=&local;
   }
 }
 nativeDraw(specData,src,mesh,a,b,pose,list,flags,wear);
}
struct Scope {
 uintptr_t site;
 bool used;
 bool box=false, selected=false; int size=0;
 alignas(32) unsigned char copy[0x370];
};
thread_local Scope* current=nullptr;
// Only the initial shape request within the selected solo spawn is eligible.
using Shape=void**(*)(void**,float,float);
Shape oldShape;
// The game's compound builder consumes a [begin,end) range synchronously.
struct alignas(16) Child {
 float pos[4],rotation[4],extent[4],reserved[4];
};
struct Span {const Child *begin,*end;};
static_assert(sizeof(Child)==64 && offsetof(Child,extent)==32);
using Compound=void**(*)(void**,const Span*);
Compound compound;
constexpr float R=.61886f;
constexpr float grip=.95f, holdFactor=1200.f;
using Hold=float(*)(void*,void*,float,float);
Hold nativeHold;
constexpr Child part(float x,float y,float z,float a,float b,float c){
 return {{x,y,z,z},{0,0,0,1},{a,b,c,c},{}};
}
constexpr auto partsForBlock(int k=0){
 float H=sizes[k].h,W=sizes[k].w,F=-H+.24754f;
 struct Pieces {Child boxes[11];};
 Pieces v{};
 v.boxes[0]=part(0,(H+F)/2,0,W,(H-F)/2,1.5f);
 // Four feet around an open 0.619 x 1.5 m pocket.
 for(int i=0;i<2;i++){
   float sign=i?1.f:-1.f;
   v.boxes[1+i]=part(sign*(W+R*.5f)/2,(F-H)/2,0,(W-R*.5f)/2,(F+H)/2,1.5f);
   v.boxes[3+i]=part(0,(F-H)/2,sign*1.125f,R*.5f,(F+H)/2,.375f);
 }
 // Six courses approximate the tapered key at the midpoint of each slice.
 constexpr float height=.22279f;
 for(int i=0;i<6;i++){
   float t=(i+.5f)/6.f;
   v.boxes[5+i]=part(0,H+t*height,0,R*(.4f-.1f*t),height/12, .60f-.15f*t);
 }
 return v;
}
constexpr auto pieces=partsForBlock();
constexpr auto doubleParts(){
 struct Pair {Child boxes[22];};
 Pair p{};
 for(int i=0;i<22;i++){
    p.boxes[i]=pieces.boxes[i%11];
    p.boxes[i].pos[2]+=i<11?-1.5f:1.5f;
    p.boxes[i].pos[3]=p.boxes[i].pos[2];
 }
 return p;
}
constexpr auto paired=doubleParts();
void** chooseShape(void** out,float radius,float longitudinal){
 Scope* s=current;
 if(!s || !s->selected || !out)return oldShape(out,radius,longitudinal);
 s->selected=false;
 if(!(fabs(radius-sizes[s->size].h)<.0001f && fabs(longitudinal-.5f*sizes[s->size].length)<.0001f)){
   api->Log(id,"066 dimensions rejected %.4f %.4f",radius,longitudinal);
   return oldShape(out,radius,longitudinal);
 }
 Span span=s->size?Span{paired.boxes,paired.boxes+22}:Span{pieces.boxes,pieces.boxes+11};
 void* built=nullptr;
 compound(&built,&span);
 if(!built){
   api->Log(id,"066 compound unavailable, using cylinder");
   return oldShape(out,radius,longitudinal);
 }
 *out=built;
 api->Log(id,"066 box created for lab block, %d parts, %.0f kg friction %.2f",int(span.end-span.begin),sizes[s->size].mass,grip);
 return out;
}
struct Guard {
 Scope* old=current;
 explicit Guard(Scope* s){current=s;}
 ~Guard(){current=old;}
};
const void* spec(uintptr_t site,int kind){
 const void* original=lookup(site,kind);
 Scope* s=current;
 if(!s || !original || kind!=1 || s->site!=site || s->used)return original;
 s->used=true;
 float dimensions[2];
 memcpy(dimensions,original,sizeof dimensions);
 if(!(dimensions[0]>7.10f && dimensions[0]<7.13f &&
      dimensions[1]>1.066f && dimensions[1]<1.068f)){
   api->Log(id,"066 unexpected dimensions %.4f %.4f, stock retained",dimensions[0],dimensions[1]);
   return original;
 }
 // Borrow nested data only for synchronous construction. No cache writes.
 memcpy(s->copy,original,sizeof s->copy);
 const float length=sizes[s->size].length;
 memcpy(s->copy,&length,sizeof length);
 float bore=sizes[s->size].h/.58f;
 memcpy(s->copy+4,&bore,4);
 memcpy(s->copy+8,&sizes[s->size].mass,4);
 memcpy(s->copy+12,&grip,sizeof grip);
 s->selected=s->box;
 armed.store(true);
 api->Log(id,"066 selected %.0f m spec for lab block",length);
 return s->copy;
}
// Only the dispatcher's temporary type string is constructed with the pipe type.
// The catalogue entry, delivery name and price stay independent.
using CopyKind=void*(*)(void*,const char*,size_t);
CopyKind copyKind;
void* dispatch(void* dst,const char* src,size_t len){
 if(ready && indexOf(src,len)>=0 && api->Session(nullptr)==0){
   api->Log(id,"066 dispatching material to small pipe builder");
   return copyKind(dst,"pipe_small",10);
 }
 return copyKind(dst,src,len);
}
struct Eyes {unsigned char *begin,*end,*capacity;};
using BuildEyes=Eyes*(*)(Eyes*,float,float);
BuildEyes buildEyes;
struct Vec {float x,y,z,w;};
constexpr Vec anchors[]={
 {-.43f,R+.035f,1.05f,1.05f},{.43f,R+.035f,1.05f,1.05f},
 {-.43f,R+.035f,-1.05f,-1.05f},{.43f,R+.035f,-1.05f,-1.05f},
 {0,.16f,1.52f,1.52f},{0,.16f,-1.52f,-1.52f}};
Eyes* eyes(Eyes* out,float bore,float length){
 auto result=buildEyes(out,bore,length);
 if(!current || !current->used || !current->box || !out || result!=out ||
    length!=sizes[current->size].length || fabs(bore*.58f-sizes[current->size].h)>.001f)return result;
 if(!out->begin || uintptr_t(out->end)-uintptr_t(out->begin)!=6*0x90){
   api->Log(id,"066 eye count mismatch, using native points");return result;
 }
 for(int i=0;i<6;i++){
   Vec v;memcpy(&v,out->begin+i*0x90+16,16);
   float dist=sqrtf(v.x*v.x+v.y*v.y+v.z*v.z);
   if(!(fabs(dist-(i<4?bore*.58f:hypotf(bore*.58f,length*.5f)))<.002f)){
      api->Log(id,"066 eye %d unexpected distance %.3f, using native points",i,dist);return result;
   }
 }
 for(int i=0;i<6;i++){
   unsigned char* row=out->begin+i*0x90;
   Vec pos=anchors[i];
   const Size& size=sizes[current->size];
   if(i<4){pos.x=copysignf(size.w-.18886f,pos.x);pos.y=size.h+.035f;}
   pos.z=copysignf(length*.5f+(i<4?-.45f:.02f),pos.z);pos.w=pos.z;
   memcpy(row+16,&pos,16);
   if(i<4){constexpr Vec up{0,1,0,0};memcpy(row+32,&up,16);}
 }
 api->Log(id,"066 four lift and two end points applied");
 return result;
}
uintptr_t factory(uintptr_t site,const Text* kind,Text* name,void* request){
 bool active=ready && site && equals(kind,"pipe_small") && name && selectedName(name->data,name->size) &&
    api->Session(nullptr)==0;
 Scope scope{site};
 scope.box=active; if(active)scope.size=variant(name->data,name->size);
 Guard guard(active?&scope:nullptr);
 return makePipe(site,kind,name,request);
}
}
extern "C" float scaleHold(void* ground,void* centre,float radius,float coeff,uintptr_t machine){
 char name[32]{};
 if(armed.load(std::memory_order_relaxed) && machine && radius>.49f && radius<2.01f &&
    api->Session(nullptr)==0 && block(machine,name)){
    coeff*=holdFactor;
    static std::atomic_flag logged=ATOMIC_FLAG_INIT;
    if(!logged.test_and_set())api->Log(id,"066 hold coefficient %.3f",coeff);
 }
 return nativeHold(ground,centre,radius,coeff);
}
// Two callers use the same pipe-splitting routine. Keep each loader chain separate.
using Fracture=void(*)(uintptr_t,uint64_t,float);
Fracture originalBreak[2]{};
template<int I> void fracture(uintptr_t site,uint64_t slot,float force){
 if(ready && armed.load(std::memory_order_relaxed) && site && api->Session(nullptr)==0){
   uintptr_t table=0,range[2]{},machine=0;
   memcpy(&table,(const void*)(site+0x11890),8);
   if(table)memcpy(range,(const void*)table,16);
   if(range[0] && range[1]>=range[0] && slot<(range[1]-range[0])/8){
      memcpy(&machine,(const void*)(range[0]+slot*8),8);
      char name[32]{};
      if(machine && block(machine,name)){
        static std::atomic_flag once=ATOMIC_FLAG_INIT;
        if(!once.test_and_set())api->Log(id,"066 blocked fracture route %d on %s",I,name);
        return;
      }
   }
 }
 originalBreak[I](site,slot,force);
}

// 25c710534b58. The native builder fills a 184-byte temporary before
// comparison/insertion. Only its two invert elevations are adjusted.
using Culvert=void*(*)(void*,uintptr_t,uint64_t);
Culvert nativeCulvert;
void* waterRecord(void* out,uintptr_t site,uint64_t slot){
 auto result=nativeCulvert(out,site,slot);
 if(!out || result!=out || !ready || !armed.load(std::memory_order_relaxed) ||
    !site || api->Session(nullptr)!=0)return result;
 uintptr_t table=0,range[2]{},machine=0;
 memcpy(&table,(void*)(site+0x11890),8);
 if(table)memcpy(range,(void*)table,16);
 if(!range[0] || range[1]<range[0] || slot>=(range[1]-range[0])/8)return result;
 memcpy(&machine,(void*)(range[0]+slot*8),8);
 char name[32]{};
 if(!machine || !block(machine,name))return result;
 auto bytes=static_cast<unsigned char*>(out);
 uint32_t owner;
 float a,b;
 memcpy(&owner,bytes+0x98,4);
 memcpy(&a,bytes+4,4);
 memcpy(&b,bytes+16,4);
 if(owner!=slot || !std::isfinite(a) || !std::isfinite(b))return result;
 a+=100.f;b+=100.f;
 memcpy(bytes+4,&a,4);
 memcpy(bytes+16,&b,4);
 static std::atomic_flag seen[2]{};
 if(!seen[!memcmp(name,"delivered_bert_rd",17)].test_and_set())
   api->Log(id,"066 raised water openings %s slot %llu Y %.3f %.3f",name,(unsigned long long)slot,a,b);
 return result;
}
extern "C" void holdBridge();
static bool listed=false;
struct Row {
    const char* name;
    const char* label;
    const char* detail;
    uint64_t flags;
};

struct Catalog {
    const Row* rows;
    uint64_t count;
};

static_assert(sizeof(Row) == 32);

static bool Writable(const void* ptr, size_t length) {
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(ptr, &info, sizeof(info)))
        return false;

    const auto start = reinterpret_cast<uintptr_t>(ptr);
    const auto base = reinterpret_cast<uintptr_t>(info.BaseAddress);

    return info.State == MEM_COMMIT &&
        info.Protect == PAGE_READWRITE &&
        start >= base &&
        length <= info.RegionSize &&
        start - base <= info.RegionSize - length;
}

static void TestCatalog(const char* key) {
    int player = -1;

    if (!api->Session || api->Session(&player) != 0) {
        api->Log(id, "Single-player test only.");
        return;
    }

    auto base = reinterpret_cast<const unsigned char*>(api->game);

    const unsigned char expected[] = {
        0x41,0x57,0x41,0x56,0x41,0x55,
        0x41,0x54,0x55,0x57,0x56,0x53,
        0x48,0x81,0xec,0x58,0x01,0x00,0x00
    };

    if (!base ||
        std::memcmp(base + 0x50BD60, expected, sizeof(expected)) ||
        base[0x50BEE1] != 0x41 ||
        base[0x50BEE2] != 0xB8) {
        api->Log(id, "Catalogue build check failed.");
        return;
    }

    uint32_t bytes = 0;
    std::memcpy(&bytes, base + 0x50BEE3, sizeof(bytes));

    if (bytes != 34 * sizeof(Row)) {
        api->Log(id, "Unexpected stock catalogue bytes: %u", bytes);
        return;
    }

    using CatalogFn = void* (*)(void*);
    auto getCatalog = reinterpret_cast<CatalogFn>(
        reinterpret_cast<uintptr_t>(base) + 0x50BD60
    );

    Catalog cat{};
    getCatalog(&cat);

    if (!cat.rows || cat.count < 35 || cat.count > 4096) {
        api->Log(id, "Invalid catalogue or no mod rows.");
        return;
    }

    api->Log(id, "Catalogue contains %llu rows.",
        (unsigned long long)cat.count);

    const Row* target = nullptr;
    unsigned pipes = 0;
    unsigned matches = 0;

    for (uint64_t i = 0; i < cat.count; ++i) {
        const Row& row = cat.rows[i];
        if (!row.name) continue;

        uint64_t type = row.flags & 0xffff;

        if (i < 34 && !std::strcmp(row.name, "pipe")
            && type == 0x103)
            pipes |= 1;

        if (i < 34 && !std::strcmp(row.name, "pipe_small")
            && type == 0x103)
            pipes |= 2;

        if (!std::strcmp(row.name,key) ||
            !std::strcmp(row.name, "pipe") ||
            !std::strcmp(row.name, "pipe_small")) {
            api->Log(id, "Row %llu %s category=0x%llX flags=0x%llX",
                (unsigned long long)i, row.name,
                (unsigned long long)type,
                (unsigned long long)row.flags);
        }

        if (i >= 34 && !std::strcmp(row.name,key)) {
            target = &row;
            ++matches;
        }
    }

    if (pipes != 3 || matches != 1 || !target) {
        api->Log(id, "Pipe or block validation failed. No change.");
        return;
    }

    const uint64_t original = target->flags;
    const uint64_t category = original & 0xffff;

    if (category != 0x101 && category != 0x103) {
        api->Log(id, "Unexpected block category. No change.");
        return;
    }

    if (!Writable(&target->flags, sizeof(uint64_t))) {
        api->Log(id, "Catalogue row is read-only. No change.");
        return;
    }

    if(category==0x103){listed=true;return;}
    const uint64_t next=(original & ~uint64_t(0xffff)) | 0x103;
    auto field = const_cast<uint64_t*>(&target->flags);

    if (reinterpret_cast<uintptr_t>(field) % 8 != 0) {
        api->Log(id, "Unaligned category field. No change.");
        return;
    }

    auto before = InterlockedCompareExchange64(
        reinterpret_cast<volatile LONG64*>(field),
        static_cast<LONG64>(next),
        static_cast<LONG64>(original)
    );

    if (static_cast<uint64_t>(before) != original) {
        api->Log(id, "Catalogue changed during test. Aborted.");
        return;
    }

    listed=true;
    api->Log(id,"066 listed %s in Materials",key);
}
static void Frame(uintptr_t site){
 static uintptr_t last=0;
 static unsigned tries=0;
 if(site!=last){last=site;listed=false;tries=0;}
 if(!site || listed || !ready || api->Session(nullptr)!=0)return;
 if(tries<600 && tries++%60==0){
   bool all=true;
   for(auto& item:sizes){listed=false;TestCatalog(item.key);all=all && listed;}
   listed=all;
 }
}

BOOL WINAPI DllMain(HINSTANCE,DWORD reason,LPVOID){
 if(reason!=DLL_PROCESS_ATTACH)return TRUE;
 api=MLBind();
 if(!api || api->version<5 || !api->game_id || strcmp(api->game_id,"25c710534b58") ||
    !api->HookCall || !api->Session)return TRUE;
 void* original=nullptr;
 if(!api->HookCall(id,0xf0ce0d,0xef4bc0,(void*)spec,&original))return TRUE;
 lookup=reinterpret_cast<Lookup>(original);
 original=nullptr;
 if(!api->HookCall(id,0x105852a,0xf0cda0,(void*)factory,&original))return TRUE;
 makePipe=reinterpret_cast<Make>(original);
 original=nullptr;
 if(!api->MachineName || !api->HookCall(id,0xd20b0b,0x45a7b0,(void*)flatCut,&original))return TRUE;
 nativeCut=reinterpret_cast<Cut>(original);
 original=nullptr;
 if(!api->HookCall(id,0x45c5d5,0x45b910,(void*)draw,&original))return TRUE;
 nativeDraw=reinterpret_cast<Draw>(original);
 uintptr_t base=reinterpret_cast<uintptr_t>(api->game);
 if(!base)return TRUE;
 compound=reinterpret_cast<Compound>(base+0x44e480);
 original=nullptr;
 if(!api->HookCall(id,0xd4849c,0x45a110,(void*)holdBridge,&original))return TRUE;
 nativeHold=reinterpret_cast<Hold>(original);
 original=nullptr;
 if(!api->HookCall(id,0x44ddf0,0x44da30,(void*)chooseShape,&original))return TRUE;
 oldShape=reinterpret_cast<Shape>(original);
 original=nullptr;
 if(!api->HookCall(id,0x45d78e,0x458b60,(void*)eyes,&original))return TRUE;
 buildEyes=reinterpret_cast<BuildEyes>(original);
 original=nullptr;
 if(!api->HookCall(id,0x1055c5a,0x1bc7f40,(void*)dispatch,&original))return TRUE;
 copyKind=reinterpret_cast<CopyKind>(original);
 original=nullptr;
 if(!api->HookCall(id,0xce208c,0xcdee60,(void*)fracture<0>,&original))return TRUE;
 originalBreak[0]=reinterpret_cast<Fracture>(original);
 original=nullptr;
 if(!api->HookCall(id,0xd4da77,0xcdee60,(void*)fracture<1>,&original))return TRUE;
 originalBreak[1]=reinterpret_cast<Fracture>(original);
 original=nullptr;
 if(!api->HookCall(id,0xd48f88,0xcde4a0,(void*)waterRecord,&original))return TRUE;
 nativeCulvert=reinterpret_cast<Culvert>(original);
 if(!api->Subscribe || !api->Subscribe(id,ML_FRAME,(void*)Frame))return TRUE;
 ready=true;
 api->Log(id,"066 factory ready");
 return TRUE;
}
