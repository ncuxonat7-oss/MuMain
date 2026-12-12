// T-188 r5: вариант A (волна) поверх r4 — см. EqSet188WaveA.inl.
// T-179: opt in only on allocated logical IDs with verified native bright materials.
#include "EqSet179.h"
#include "Render/Items/ItemDisplay.h"
#include "Eq188AlphaFlag.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include "Render/Renderer/MuRenderer.h"
#include "Render/Renderer/RenderUtils.h"
namespace EqSet179 {
namespace {
struct LightMesh { int mesh; const char* material; };
struct ItemMeshes { int key, count, first, size; };
#include "EqSet179Bindings.inl"
struct Mask188 { int key, count, mesh; const char* source; const wchar_t* mask; };
#include "EqSet188Masks.inl"
bool ArmorKey188(int key)
{
    return std::binary_search(std::begin(kArmor188),std::end(kArmor188),key);
}
int LogicalKey188(int item)
{
    return Data::Items::IsValidItemType(item)
        ? Data::Items::GetItemGroup(item)*512+Data::Items::GetItemNumber(item) : -1;
}
const Mask188* FindExternal188(BMD* model, int key, int hidden)
{
    const auto* end=std::end(kExternal188);
    const auto* row=std::lower_bound(std::begin(kExternal188),end,key,
        [](const Mask188& current,int value){ return current.key<value; });
    if(row==end || row->key!=key || row->count!=model->NumMeshs || row->mesh==hidden) return nullptr;
    const auto& mesh=model->Meshs[row->mesh];
    if(mesh.NumTriangles<=0 || mesh.Texture<0 || mesh.Texture>=model->NumMeshs ||
        (mesh.m_csTScript && mesh.m_csTScript->getHiddenMesh()) ||
        _strnicmp(model->Textures[row->mesh].FileName,row->source,32)!=0) return nullptr;
    const int source=model->IndexTexture[mesh.Texture];
    if(source==BITMAP_UNKNOWN || source==BITMAP_HIDE || !Bitmaps.FindTexture(source)) return nullptr;
    return row;
}
GLuint ExternalTexture188(const wchar_t* name)
{
    static std::unordered_map<std::wstring,GLuint> cache;
    const auto it=cache.find(name);
    if(it!=cache.end()) return it->second;
    const GLuint image=Bitmaps.LoadImage(std::wstring(L"Data\\Equilibrium\\T188\\")+name+L".jpg",GL_LINEAR,GL_CLAMP_TO_EDGE);
    return cache.emplace(name,image).first->second;
}
struct DrawBinding188 { int mesh; GLuint texture; };
struct NativeMaskR2 { int key,count,mesh; const char* source; const wchar_t* mask; };
#include "EqSet188NativeR2.inl"
void Trace188(int key,int stage,int grade,int slot,int mesh,float strength)
{
    static const bool enabled=std::getenv("EQUILIBRIUM_T188_TRACE")!=nullptr;
    static bool seen[12*512][7]={};
    if(!enabled || key<0 || key>=12*512 || stage<0 || stage>=7 || seen[key][stage]) return;
    seen[key][stage]=true;
    if(auto* f=std::fopen("T188-r5-color.log","a")){
        std::fprintf(f,"id=%d:%d stage=%d grade=%d model=%d mesh=%d power=%.3f\n",
                     key/512,key%512,stage,grade,slot,mesh,strength);
        std::fclose(f);
    }
}
bool Usable188(BMD* model,int item,int slot,int grade)
{
    if(!model || !model->Meshs || !model->Textures || !model->IndexTexture ||
       !g_pOption || g_pOption->GetRenderLevel()<1 || grade<7 || grade>15 ||
       !Data::Items::IsValidItemType(item)) return false;
    const int logical=Data::Items::ToModelSlot(item);
    return logical==slot || (ArmorKey188(LogicalKey188(item)) &&
        Render::Items::Display::GetDrawnModel(logical,grade)==slot);
}
int CollectArmor188(BMD* b,int key,int hidden,DrawBinding188* out)
{
    if(const auto* row=FindExternal188(b,key,hidden)){
        const auto tex=ExternalTexture188(row->mask);
        if(tex!=static_cast<GLuint>(BITMAP_UNKNOWN) && Bitmaps.FindTexture(tex)){
            *out={row->mesh,tex};
            return 1;
        }
    }
    int size=0;
    const auto* end=std::end(kNativeArmorR2);
    auto* row=std::lower_bound(std::begin(kNativeArmorR2),end,key,
        [](const NativeMaskR2& a,int value){return a.key<value;});
    while(row!=end && row->key==key && size<8){
        const auto& def=*row++;
        if(def.count!=b->NumMeshs || def.mesh<0 || def.mesh>=b->NumMeshs || def.mesh==hidden) continue;
        const auto& mesh=b->Meshs[def.mesh];
        if(mesh.Texture<0 || mesh.Texture>=b->NumMeshs || mesh.NumTriangles<=0 ||
           (mesh.m_csTScript && mesh.m_csTScript->getHiddenMesh()) ||
           _strnicmp(b->Textures[def.mesh].FileName,def.source,32)!=0) continue;
        // BMD stores the signed/audited overlay label by mesh ordinal. Mesh.Texture is its shared base atlas slot.
        const int src=b->IndexTexture[mesh.Texture];
        if(src==BITMAP_HIDE || src==BITMAP_UNKNOWN || !Bitmaps.FindTexture(src)) continue;
        const auto tex=ExternalTexture188(def.mask);
        if(tex!=static_cast<GLuint>(BITMAP_UNKNOWN) && Bitmaps.FindTexture(tex)) out[size++]={def.mesh,tex};
    }
    return size;
}
const LightMesh* Match(BMD* b, int item, int slot, int hidden, int grade)
{
    using namespace Data::Items;
    if (!b || !b->Meshs || !b->Textures || !b->IndexTexture || !g_pOption ||
        g_pOption->GetRenderLevel()<1 || grade<7 || grade>15 ||
        !IsValidItemType(item) || ToModelSlot(item)!=slot) return nullptr;
    const int k=GetItemGroup(item)*512+GetItemNumber(item);
    const auto* last=kItemMeshes+sizeof(kItemMeshes)/sizeof(kItemMeshes[0]);
    const auto* row=std::lower_bound(kItemMeshes,last,k,
        [](const ItemMeshes& value,int key) { return value.key<key; });
    if (row==last || row->key!=k || row->count!=b->NumMeshs) return nullptr;
    for (int j=row->first;j<row->first+row->size;++j) {
        const auto& light=kLightMeshes[j]; const int i=light.mesh;
        if (i<0 || i>=b->NumMeshs || i==hidden) continue;
        const auto& mesh=b->Meshs[i]; const int ti=mesh.Texture;
        if (ti<0 || ti>=b->NumMeshs || mesh.NumTriangles<=0 || !mesh.m_csTScript ||
            !mesh.m_csTScript->getBright() || mesh.m_csTScript->getHiddenMesh() ||
            _strnicmp(b->Textures[ti].FileName,light.material,32)!=0) continue;
        const int bmp=b->IndexTexture[ti];
        if (bmp==BITMAP_HIDE || bmp==BITMAP_UNKNOWN || !Bitmaps.FindTexture(bmp)) continue;
        return &light; // At most one separate material pass per piece.
    }
    return nullptr;
}
}
bool HasArmor(int item)
{
    return ArmorKey188(LogicalKey188(item));
}
static DrawBinding188 Binding188(BMD* b,int item,int slot,int hidden,int grade)
{
    if(!b || !b->Meshs || !b->Textures || !b->IndexTexture || !g_pOption ||
        g_pOption->GetRenderLevel()<1 || grade<7 || grade>15 ||
        !Data::Items::IsValidItemType(item)) return {-1,static_cast<GLuint>(BITMAP_UNKNOWN)};
    const int logicalSlot=Data::Items::ToModelSlot(item);
    if(logicalSlot!=slot && (!HasArmor(item) || Render::Items::Display::GetDrawnModel(logicalSlot,grade)!=slot))
        return {-1,static_cast<GLuint>(BITMAP_UNKNOWN)};
    const int key=LogicalKey188(item);
    if(const auto* row=FindExternal188(b,key,hidden)){
        const auto tex=ExternalTexture188(row->mask);
        if(tex!=static_cast<GLuint>(BITMAP_UNKNOWN) && Bitmaps.FindTexture(tex)) return {row->mesh,tex};
    }
    if(const auto* native=Match(b,item,logicalSlot,hidden,grade))
        return {native->mesh,static_cast<GLuint>(b->IndexTexture[b->Meshs[native->mesh].Texture])};
    return {-1,static_cast<GLuint>(BITMAP_UNKNOWN)};
}
struct AquaCoverageR4 { int key,count,mesh,slot; const char* ordinal; const char* diffuse; const wchar_t* mask; };
#include "EqSet188CoverageR4.inl"
#include "EqSet188WaveA.inl"
static bool AquaArmorR4(int key)
{
    return ArmorKey188(key) && !std::binary_search(std::begin(kMantra188),std::end(kMantra188),key);
}
static GLuint AquaImageR4(const wchar_t* name)
{
    static std::unordered_map<std::wstring,GLuint> cache;
    const auto i=cache.find(name);
    if(i!=cache.end()) return i->second;
    const auto id=Bitmaps.LoadImage(std::wstring(L"Data\\Equilibrium\\T188\\")+name+L".tga",GL_LINEAR,GL_CLAMP_TO_EDGE);
    return cache.emplace(name,id).first->second;
}
static int CollectAquaR4(BMD* b,int key,int hidden,DrawBinding188* out)
{
    const auto* end=std::end(kAquaCoverageR4);
    auto* row=std::lower_bound(std::begin(kAquaCoverageR4),end,key,
        [](const AquaCoverageR4& x,int value){return x.key<value;});
    int count=0;
    while(row!=end && row->key==key && count<16){
        const auto& a=*row++;
        if(a.count!=b->NumMeshs || a.mesh<0 || a.mesh>=b->NumMeshs || a.mesh==hidden ||
           a.slot<0 || a.slot>=b->NumMeshs) continue;
        const auto& m=b->Meshs[a.mesh];
        if(m.Texture!=a.slot || m.NumTriangles<=0 ||
           (m.m_csTScript && m.m_csTScript->getHiddenMesh()) ||
           _strnicmp(b->Textures[a.mesh].FileName,a.ordinal,32)!=0 ||
           _strnicmp(b->Textures[a.slot].FileName,a.diffuse,32)!=0) continue;
        const int orig=b->IndexTexture[a.slot];
        if(orig==BITMAP_HIDE || orig==BITMAP_UNKNOWN || !Bitmaps.FindTexture(orig)) continue;
        const auto texture=AquaImageR4(a.mask);
        if(texture!=static_cast<GLuint>(BITMAP_UNKNOWN) && Bitmaps.FindTexture(texture) &&
           Bitmaps.GetTexture(texture)->Components==4) out[count++]={a.mesh,texture};
    }
    return count;
}

bool Ready(BMD* model, int item, int modelSlot, int hidden, int grade)
{
    const int key=LogicalKey188(item);
    if(!ArmorKey188(key)) return Binding188(model,item,modelSlot,hidden,grade).mesh>=0;
    if(!Usable188(model,item,modelSlot,grade)){Trace188(key,0,grade,modelSlot,hidden,0.f);return false;}
    DrawBinding188 matches[16]{};
    const int n=AquaArmorR4(key)?CollectAquaR4(model,key,hidden,matches):CollectArmor188(model,key,hidden,matches);
    Trace188(key,n?2:1,grade,modelSlot,n?matches[0].mesh:hidden,static_cast<float>(n));
    return n>0;
}
void Draw(BMD* model, int item, int slot, int hidden, int grade)
{
    const int key=LogicalKey188(item);
    const bool armor=ArmorKey188(key);
    if(AquaArmorR4(key)){
        if(!Usable188(model,item,slot,grade) || !std::isfinite(WorldTime)) return;
        DrawBinding188 colored[16]{};
        const int n=CollectAquaR4(model,key,hidden,colored);
        if(!n) return;
        const double t188=WaveA188::PulseTime(key,grade,WorldTime);
        const float beat=0.5f+0.5f*std::sin(static_cast<float>(t188*Render::Items::EquilibriumTurquoiseDev::CommonPulseSpeed));
        const float gradeStrength=0.24f+0.67f*static_cast<float>(grade-7)/8.f;
        const float opacity=beat*gradeStrength;
        if(beat<0.16f) Trace188(key,3,grade,slot,colored[0].mesh,opacity);
        if(beat>0.84f) Trace188(key,4,grade,slot,colored[0].mesh,opacity);
        if(opacity<0.002f) return;
        EquilibriumWeaponFx::RenderState saved(model);
        Vector(1.f,1.f,1.f,model->BodyLight);
        for(int i=0;i<n;++i)
            model->RenderMesh(colored[i].mesh,RENDER_TEXTURE|kEq188AlphaFlag,opacity,-1,1.f,0.f,0.f,static_cast<int>(colored[i].texture));
        float bandCenter=0.f,bandEnvelope=0.f;
        if(WaveA188::Active(key,grade) && WaveA188::Band(key,WaveA188::Phase(WorldTime),bandCenter,bandEnvelope)){
            Trace188(key,5,grade,slot,colored[0].mesh,bandCenter);
            WaveA188::Draw(model,key,colored,n,bandCenter,bandEnvelope,false);
        }
        return;
    }
    DrawBinding188 matches[8]{};
    int count=0;
    if(armor){
        if(!Usable188(model,item,slot,grade)) return;
        count=CollectArmor188(model,key,hidden,matches);
    }else{
        const auto raw=Binding188(model,item,slot,hidden,grade);
        if(raw.mesh>=0){matches[0]=raw;count=1;}
    }
    if(!count || !std::isfinite(WorldTime)) return;
    const double t188=WaveA188::PulseTime(key,grade,WorldTime);
    const float gain=static_cast<float>(Render::Items::EquilibriumTurquoiseDev::Intensity(grade,t188));
    if(!(gain>0.f)) return;
    const auto& aqua=Render::Items::EquilibriumTurquoiseDev::Turquoise;
    const bool mantra=std::binary_search(std::begin(kMantra188),std::end(kMantra188),key);
    const float wave=0.5f+0.5f*std::sin(static_cast<float>(t188*Render::Items::EquilibriumTurquoiseDev::CommonPulseSpeed));
    const float mix=0.42f*wave;
    const float strength=gain*(mantra?0.70f:1.f);
    constexpr float warmth[]={0.82f,0.50f,0.16f};
    EquilibriumWeaponFx::RenderState saved(model);
    for(int c=0;c<3;++c)
        model->BodyLight[c]=strength*(mantra?warmth[c]*(1.f-mix)+static_cast<float>(aqua[c])*mix:static_cast<float>(aqua[c]));
    if(armor){
        // Emissive masks retain the item UV but must not be multiplied by world lighting.
        for(int i=0;i<count;++i){
            model->RenderMesh(matches[i].mesh,RENDER_TEXTURE|RENDER_BRIGHT,1.f,-2,1.f,0.f,0.f,static_cast<int>(matches[i].texture));
        }
        float bandCenter=0.f,bandEnvelope=0.f;
        if(mantra && WaveA188::Active(key,grade) && WaveA188::Band(key,WaveA188::Phase(WorldTime),bandCenter,bandEnvelope)){
            Trace188(key,5,grade,slot,matches[0].mesh,bandCenter);
            WaveA188::Draw(model,key,matches,count,bandCenter,bandEnvelope,true);
        }
        if(wave<0.20f) Trace188(key,3,grade,slot,matches[0].mesh,strength);
        if(wave>0.80f) Trace188(key,4,grade,slot,matches[0].mesh,strength);
    }else{
        model->RenderMesh(matches[0].mesh,RENDER_TEXTURE|RENDER_BRIGHT,1.f,matches[0].mesh,1.f,0.f,0.f,static_cast<int>(matches[0].texture));
        BindTexture(static_cast<int>(matches[0].texture));
    }
}
}