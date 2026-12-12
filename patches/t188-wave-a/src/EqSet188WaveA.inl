// T-188 r5 · вариант A «волна» (Рома 12.12 08:43, PR #171 в Equilibrium-Claude).
// Только тестовый клиент. Только группы 7 (шлем) и 8 (нагрудник), только +15.
// Общий цикл 5,2 с; около пика дыхания узкая бирюзовая полоса идёт от груди через плечи к шлему.
// Полоса считается по высоте вершин уже сшитой брони (VertexTransform), поэтому держится на модели
// при повороте камеры и движении. Рисуется по тем же маскам, что и r4: золото и белое не задевает.
// Без вспышек, искр, колец и штатного блеска. Ниже +15 и на прочих слотах всё как в r4.
//
// Калибровка под эталон Астры (src/pulse.js) без пересборки:
//   EQUILIBRIUM_T188_WAVE=0                     — волна выключена, 5,2 с остаётся (сравнение с r4-пульсом)
//   EQUILIBRIUM_T188_WAVE=cycle,from,to,sigA,sigH,eq,mantra
//     cycle  — длина цикла, мс (5200)
//     from,to — окно прохода волны в долях цикла (0.36,0.64); пик дыхания в 0.5
//     sigA,sigH — ширина полосы в долях высоты нагрудника и шлема (0.07,0.14)
//     eq     — сила полосы Equilibrium, добавка к альфе маски (0.55)
//     mantra — сила полосы Mantra, доля бирюзы в аддитивном проходе (0.75)
//   EQUILIBRIUM_T188_TRACE=1 пишет в T188-r5-color.log фазы и высоты частей (как в r4).
namespace WaveA188 {
// Разбор числа без локали: клиент вызывает setlocale, и на ru-RU sscanf/strtod ждут запятую,
// а запятая здесь — разделитель полей. Только цифры, одна точка, знак минус.
inline const char* Number188(const char* c,double& out,bool& ok)
{
    ok=false;
    while(*c==' ') ++c;
    bool neg=false;
    if(*c=='-'){ neg=true; ++c; }
    double v=0.,scale=1.;
    bool digits=false,dot=false;
    for(;*c && *c!=',';++c){
        if(*c>='0' && *c<='9'){
            digits=true;
            if(dot){ scale*=.1; v+=(*c-'0')*scale; } else v=v*10.+(*c-'0');
        }else if(*c=='.' && !dot) dot=true;
        else if(*c==' ') continue;
        else { while(*c && *c!=',') ++c; return c; }
    }
    if(digits){ out=neg?-v:v; ok=true; }
    return c;
}
inline int ParseList188(const char* env,double* v,int max)
{
    int n=0;
    const char* c=env;
    for(int i=0;i<max;++i){
        bool ok=false;
        double x=0.;
        c=Number188(c,x,ok);
        if(ok){ v[i]=x; ++n; }
        if(*c!=',') break;
        ++c;
    }
    return n;
}
struct Params { double cycle=5200.; float from=.36f,to=.64f,sigArmor=.07f,sigHelm=.14f,eq=.55f,mantra=.75f; bool wave=true; };
inline const Params& Get()
{
    static const Params p=[]{
        Params r;
        const char* env=std::getenv("EQUILIBRIUM_T188_WAVE");
        if(!env || !*env) return r;
        if(env[0]=='0' && env[1]==0){ r.wave=false; return r; }
        double v[7]={r.cycle,r.from,r.to,r.sigArmor,r.sigHelm,r.eq,r.mantra};
        const int n=ParseList188(env,v,7);
        if(n<=0) return r;
        if(v[0]>=1000. && v[0]<=20000.) r.cycle=v[0];
        if(v[1]>=0. && v[2]<=1. && v[1]<v[2]){ r.from=static_cast<float>(v[1]); r.to=static_cast<float>(v[2]); }
        if(v[3]>.005 && v[3]<.5) r.sigArmor=static_cast<float>(v[3]);
        if(v[4]>.005 && v[4]<.5) r.sigHelm=static_cast<float>(v[4]);
        if(v[5]>=0. && v[5]<=1.) r.eq=static_cast<float>(v[5]);
        if(v[6]>=0. && v[6]<=1.) r.mantra=static_cast<float>(v[6]);
        return r;
    }();
    return p;
}
// Шлем и нагрудник +15 — единственная область варианта A.
inline bool Active(int key,int grade)
{
    const int group=key/512;
    return grade==15 && (group==7 || group==8) && ArmorKey188(key);
}
inline float Phase(double ms)
{
    const double c=Get().cycle;
    double p=std::fmod(ms,c)/c;
    if(p<0.) p+=1.;
    return static_cast<float>(p);
}
// Время для формул r4 (sin(t*CommonPulseSpeed)): тот же пульс, но цикл 5,2 с и пик дыхания в фазе 0.5.
inline double PulseTime(int key,int grade,double ms)
{
    if(!Active(key,grade)) return ms;
    const double period=6.283185307179586/Render::Items::EquilibriumTurquoiseDev::CommonPulseSpeed;
    return (static_cast<double>(Phase(ms))-.25)*period;
}
// Центр полосы по высоте части (0 — низ, 1 — верх) и мягкая огибающая окна, либо false.
// Путь: нагрудник от середины груди (0.35) до плеч (1.0) за первые 60 % окна, затем шлем снизу доверху.
inline bool Band(int key,float phase,float& center,float& envelope)
{
    const auto& p=Get();
    if(!p.wave || phase<p.from || phase>p.to) return false;
    const float s=(phase-p.from)/(p.to-p.from);
    envelope=std::sin(3.14159265f*s);
    constexpr float split=.6f, overlap=.06f;
    if(key/512==8){
        if(s>split+overlap) return false;
        center=.35f+.65f*std::min(s/split,1.f+overlap/split);
    }else{
        if(s<split-overlap) return false;
        center=(s-split)/(1.f-split);
    }
    return envelope>.01f;
}
inline void TraceRange(int key,float zmin,float zmax)
{
    static const bool enabled=std::getenv("EQUILIBRIUM_T188_TRACE")!=nullptr;
    static bool seen[2]={};
    static bool params=false;
    const int g=key/512-7;
    if(enabled && !params){
        params=true;
        const auto& q=Get();
        if(auto* f=std::fopen("T188-r5-color.log","a")){
            const char* env=std::getenv("EQUILIBRIUM_T188_WAVE");
            std::fprintf(f,"waveA params env=%s wave=%d cycle=%d from=%d to=%d sigA=%d sigH=%d eq=%d mantra=%d (x1000)\n",
                         env?env:"-",q.wave?1:0,static_cast<int>(q.cycle),static_cast<int>(q.from*1000.f),
                         static_cast<int>(q.to*1000.f),static_cast<int>(q.sigArmor*1000.f),static_cast<int>(q.sigHelm*1000.f),
                         static_cast<int>(q.eq*1000.f),static_cast<int>(q.mantra*1000.f));
            std::fclose(f);
        }
    }
    if(!enabled || g<0 || g>1 || seen[g]) return;
    seen[g]=true;
    if(auto* f=std::fopen("T188-r5-color.log","a")){
        std::fprintf(f,"waveA id=%d:%d zmin=%.1f zmax=%.1f cycle=%.0f window=%.2f-%.2f\n",
                     key/512,key%512,zmin,zmax,Get().cycle,Get().from,Get().to);
        std::fclose(f);
    }
}
// Один дополнительный проход по маскам части: цвет/альфа по вершинам = гаусс от высоты.
// mantra=false: аддитивно (SRC_ALPHA, ONE) по бирюзовой маске r4: золото и белое (альфа 0) не светятся.
//   r5/r6 рисовали тем же альфа-смешиванием, что и пульс r4: та же бирюза поверх той же бирюзы
//   на экране почти не меняла цвет — Рома не увидел волну. С r8 полоса добавляет свет.
// mantra=true: аддитивный проход по маскам T-181 с бирюзой (как r4 Mantra, только полоса).
// Счётчик для проверки до показа: сколько вершин реально в полосе (раз в ~2 с на часть).
inline void TraceHot(int key,int hot,int total,float center)
{
    static const bool enabled=std::getenv("EQUILIBRIUM_T188_TRACE")!=nullptr;
    static double last[2]={-1e9,-1e9};
    static int lines=0;
    const int g=key/512-7;
    if(!enabled || g<0 || g>1 || lines>=60 || WorldTime-last[g]<2000.) return;
    last[g]=WorldTime; ++lines;
    if(auto* f=std::fopen("T188-r5-color.log","a")){
        std::fprintf(f,"waveA drawn id=%d:%d hot=%d of %d center=%d (x1000)\n",key/512,key%512,hot,total,static_cast<int>(center*1000.f));
        std::fclose(f);
    }
}
inline void Draw(BMD* b,int key,const DrawBinding188* list,int count,float center,float envelope,bool mantra)
{
    if(!b || count<=0) return;
    float zmin=1e30f,zmax=-1e30f;
    for(int i=0;i<count;++i){
        const int mi=list[i].mesh;
        if(mi<0 || mi>=b->NumMeshs || mi>=MAX_MESH) continue;
        b->EnsureCpuVertices(mi);
        const auto& m=b->Meshs[mi];
        for(int v=0;v<m.NumVertices && v<MAX_VERTICES;++v){
            const float z=VertexTransform[mi][v][2];
            zmin=std::min(zmin,z); zmax=std::max(zmax,z);
        }
    }
    const float h=zmax-zmin;
    if(!(h>1.f)) return;
    TraceRange(key,zmin,zmax);
    const auto& p=Get();
    const float sigma=(key/512==8?p.sigArmor:p.sigHelm);
    const float inv=1.f/(2.f*sigma*sigma);
    const auto& aqua=Render::Items::EquilibriumTurquoiseDev::Turquoise;
    static thread_local std::vector<mu::Vertex3D> verts;
    int hotTotal=0,allTotal=0;
    for(int i=0;i<count;++i){
        const int mi=list[i].mesh;
        if(mi<0 || mi>=b->NumMeshs || mi>=MAX_MESH) continue;
        const auto& m=b->Meshs[mi];
        if(m.NumTriangles<=0) continue;
        verts.clear();
        verts.reserve(static_cast<size_t>(m.NumTriangles)*3);
        bool any=false;
        for(int t=0;t<m.NumTriangles;++t){
            const auto& tri=m.Triangles[t];
            if(tri.Polygon!=3) continue;
            if(tri.VertexIndex[0]<0 || tri.VertexIndex[1]<0 || tri.VertexIndex[2]<0 ||
               tri.VertexIndex[0]>=MAX_VERTICES || tri.VertexIndex[1]>=MAX_VERTICES || tri.VertexIndex[2]>=MAX_VERTICES) continue;
            for(int k=0;k<3;++k){
                const int vi=tri.VertexIndex[k];
                const float* pos=VertexTransform[mi][vi];
                const float d=(pos[2]-zmin)/h-center;
                const float w=envelope*std::exp(-d*d*inv);
                ++allTotal;
                if(w>.01f){ any=true; ++hotTotal; }
                const auto& uv=m.TexCoords[tri.TexCoordIndex[k]];
                const float g=w*p.mantra*1.6f;
                const std::uint32_t color=mantra
                    ? mu::PackABGR(static_cast<float>(aqua[0])*g,static_cast<float>(aqua[1])*g,static_cast<float>(aqua[2])*g,1.f)
                    : mu::PackABGR(1.f,1.f,1.f,w*p.eq);
                verts.push_back({pos[0],pos[1],pos[2],0.f,0.f,0.f,uv.TexCoordU,uv.TexCoordV,color});
            }
        }
        if(!any) continue;
        BindTexture(static_cast<int>(list[i].texture));
        if(mantra){
            EnableAlphaBlend();
            mu::GetRenderer().RenderTriangles(verts,0u);
        }else{
            // EnableAlphaBlend3 ставит общее состояние (глубина, отсечение); режим смешивания меняем
            // только на время прохода и возвращаем Alpha, чтобы кэш AlphaBlendType=6 оставался верным.
            EnableAlphaBlend3();
            mu::GetRenderer().SetBlendMode(mu::BlendMode::Additive);
            mu::GetRenderer().RenderTriangles(verts,0u);
            mu::GetRenderer().SetBlendMode(mu::BlendMode::Alpha);
        }
    }
    TraceHot(key,hotTotal,allTotal,center);
}
}
