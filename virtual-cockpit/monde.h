#pragma once
#include <windows.h>
#include <algorithm>
using std::min;using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <cstdio>
#include <map>
#include <memory>
#include <thread>
#include "carte.h"
#pragma comment(lib,"shlwapi")
// La carte du monde du mod : relief, immeubles, vue du ciel et icônes, fabriqués par faire_carte.py. Sans le fichier, tout reste à sec et sans icône.
enum { MAPS,SATELLITE,ORIGINAL,VUE3D,WAZE };
struct Palette { uint32_t terre,vert,eau,bati,batiBord,route,routeBord,grande,ciel,brume,itin,itinBord;float large; };
inline const Palette& palette(int style,bool nuit) {
    static const Palette p[5][2]{
        {{0xF3F1EC,0xCDE7C4,0x9AD0EA,0xE3DFD6,0xCFCAC0,0xFFFFFF,0xC9CDD3,0xFCDC86,0xCFE4F2,0xE6EDF0,0x1A73E8,0x0B4FB3,1.35f},{0x242F3E,0x22403F,0x15243A,0x2F3D50,0x3A4A5F,0x566880,0x1C2734,0x93794F,0x101823,0x1B2633,0x4C9BFF,0x1B5FC2,1.35f}},
        {{0x4A5834,0x4A5834,0x0C2642,0,0,0xA6A298,0x4C4A44,0xBDB7A6,0x7FA6C8,0xA3B7C6,0x2FA8FF,0xFFFFFF,1.15f},{0x4A5834,0x4A5834,0x0C2642,0,0,0xB79A66,0x2A2824,0xD9B571,0x0B1220,0x151F2E,0x2FA8FF,0xFFFFFF,1.15f}},
        {{0x666A6E,0x557A5E,0x3C6478,0x566273,0x3F4856,0x84858A,0x595C60,0x8E8C8A,0x5E6468,0x74787C,0x60BBFE,0xFFFFFF,1.35f},{0x0E1122,0x06302B,0x0A1A30,0x1B2236,0x2B3550,0x47464F,0x22222C,0x504E58,0x0B0D18,0x1A1C2A,0x60BBFE,0xFFFFFF,1.35f}},   // la mini-carte du jeu
        {{0x4A5834,0x4A5834,0x0C2642,0,0,0x8F8D88,0x45443F,0xA8A49A,0x86AED0,0xAEC2D2,0x2FA8FF,0xFFFFFF,1.2f},{0x4A5834,0x4A5834,0x0C2642,0,0,0xB79A66,0x24221F,0xD9B571,0x0A1020,0x162133,0x2FA8FF,0xFFFFFF,1.2f}},
        {{0xE7ECF2,0xC4E9C6,0x86D3F5,0xD5DCE8,0xC0C9D8,0xFFFFFF,0xB4C0D0,0xFFE28F,0x8ED6F6,0xD3EEF9,0x8A4DFF,0x5B25C9,1.75f},{0x2A2F45,0x28473F,0x1B4366,0x353C58,0x434B6B,0x68729A,0x1D2133,0x8784B5,0x14182A,0x23283D,0xA46BFF,0x6A34D8,1.75f}}};
    return p[std::clamp(style,0,4)][nuit];
}
inline uint32_t melange(uint32_t a,uint32_t b,float t) { int k=int(std::clamp(t,0.f,1.f)*256),r=0;for (int s=0;s<24;s+=8) { int x=(a>>s)&255,y=(b>>s)&255;r|=(x+((y-x)*k>>8))<<s; }return 0xFF000000|uint32_t(r); }
inline uint32_t hasard(int x,int y) { uint32_t h=uint32_t(x)*374761393u+uint32_t(y)*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16); }
struct Bloc { float x0,y0,x1,y1,h;uint32_t graine; };
struct Monde {
    int L=0,H=0;float x0=0,y0=0,pas=12;std::vector<int16_t> sol;std::vector<uint8_t> bati;std::vector<uint16_t> ciel;std::map<uint32_t,std::vector<uint8_t>> icones;
    bool charger(const wchar_t* nom) {
        auto f=_wfopen(nom,L"rb");if (!f) return false;Monde m;char t[4]{};
        auto lit=[&](void* o,size_t n) { return fread(o,1,n,f)==n; };
        bool ok=lit(t,4) && !memcmp(t,"VCC1",4) && lit(&m.L,4) && lit(&m.H,4) && lit(&m.x0,12) && m.L>8 && m.H>8 && m.L<=8192 && m.H<=8192 && m.pas>0;
        if (ok) { size_t n=size_t(m.L)*m.H;m.sol.resize(n);m.bati.resize(n);m.ciel.resize(n);ok=lit(m.sol.data(),n*2) && lit(m.bati.data(),n) && lit(m.ciel.data(),n*2); }
        int32_t k=0;if (ok) ok=lit(&k,4) && k>=0 && k<5000;
        for (int i=0;ok && i<k;i++) { uint32_t e[2];ok=lit(e,8) && e[1]<200000;if (ok) { std::vector<uint8_t> b(e[1]);ok=lit(b.data(),b.size());m.icones[e[0]]=std::move(b); } }
        fclose(f);if (ok) *this=std::move(m);return ok;
    }
    float hauteur(float x,float y) const { if (sol.empty()) return 5;int c=int((x-x0)/pas),l=int((y0-y)/pas);return c<0 || l<0 || c>=L || l>=H ? -50.f : sol[size_t(l)*L+c]*.1f; }
    // Les immeubles à moins de `r` mètres, sans ceux qui sont en fait des ponts ou des voies : le relief ne fait pas la différence.
    std::vector<Bloc> blocs(Lieu p,float r,const std::vector<Troncon>& t) const {
        std::vector<Bloc> o;if (bati.empty()) return o;int c0=int((p.x-r-x0)/pas),l0=int((y0-p.y-r)/pas),n=int(2*r/pas)+1;std::vector<uint8_t> g(size_t(n)*n,0);
        for (int l=0;l<n;l++) for (int c=0;c<n;c++) if (l+l0>=0 && l+l0<H && c+c0>=0 && c+c0<L) g[size_t(l)*n+c]=bati[size_t(l+l0)*L+c+c0];
        float ox=x0+c0*pas,oy=y0-l0*pas;
        for (auto& s:t) { float d=std::hypot(s.b.x-s.a.x,s.b.y-s.a.y);int k=int(d/4)+1;for (int i=0;i<=k;i++) { int c=int(std::floor((s.a.x+(s.b.x-s.a.x)*i/k-ox)/pas)),l=int(std::floor((oy-s.a.y-(s.b.y-s.a.y)*i/k)/pas));if (c>=0 && l>=0 && c<n && l<n) g[size_t(l)*n+c]=0; } }
        for (int l=0;l<n;l++) for (int c=0;c<n;c++) {
            int h=g[size_t(l)*n+c];if (h<3) continue;auto pareil=[&](int L2,int C2) { if (L2>=n || C2>=n) return false;int q=g[size_t(L2)*n+C2];return q>=3 && std::abs(q-h)<=max(3,h/5); };
            int w=1,k=1;while (w<5 && pareil(l,c+w)) w++;for (bool ok=true;k<5 && ok;) { for (int i=0;i<w;i++) ok=ok && pareil(l+k,c+i);if (ok) k++; }
            for (int i=0;i<k;i++) for (int j=0;j<w;j++) g[size_t(l+i)*n+c+j]=0;
            float x=ox+c*pas,y=oy-l*pas,m=1.2f;o.push_back({x+m,y-k*pas+m,x+w*pas-m,y-m,float(h),hasard(c+c0,l+l0)});
        }
        return o;
    }
};
// Un carré de carte peint d'avance : (ox,oy) est son coin nord-ouest, m la taille d'un point en mètres.
struct Niveau {
    float ox=0,oy=0,m=1;int n=0;std::vector<uint32_t> px;
    bool dedans(float x,float y) const { return x>ox+2*m && y<oy-2*m && x<ox+(n-2)*m && y>oy-(n-2)*m; }
};
struct Plaque { Lieu centre;int style=ORIGINAL;bool nuit=false;Niveau v[3];std::vector<Bloc> blocs; };
class Atelier {
    using C=Gdiplus::Color;static C col(uint32_t c,int a=255) { return C(BYTE(a),(c>>16)&255,(c>>8)&255,c&255); }
    // Le sol : terre, verdure, mer ou vue du ciel. Lissé en B-spline, car le relief du jeu n'a qu'un point tous les 12 m.
    static void terrain(const Monde& w,Niveau& v,int style,const Palette& p) {
        const bool ciel=style==SATELLITE || style==VUE3D;const int n=v.n;
        auto bande=[&](int de,int a) {
            std::vector<float> h(w.L ? w.L : 1),r(h.size()),g(h.size()),b(h.size());
            for (int y=de;y<a;y++) {
                uint32_t* o=&v.px[size_t(y)*n];float wy=v.oy-(y+.5f)*v.m;if (w.sol.empty()) { std::fill(o,o+n,0xFF000000|p.terre);continue; }
                auto poids=[](float f,float* k) { float u=1-f;k[0]=u*u*u/6;k[1]=(3*f*f*f-6*f*f+4)/6;k[2]=(3*u*u*u-6*u*u+4)/6;k[3]=f*f*f/6; };
                float ly=(w.y0-wy)/w.pas-.5f,k[4];int l=int(std::floor(ly));poids(ly-l,k);float cx=(v.ox-w.x0)/w.pas-.5f;int c0=std::clamp(int(cx)-2,0,w.L-1),c1=std::clamp(int(cx+n*v.m/w.pas)+4,0,w.L-1);
                for (int c=c0;c<=c1;c++) { h[c]=r[c]=g[c]=b[c]=0;for (int i=0;i<4;i++) { size_t q=size_t(std::clamp(l-1+i,0,w.H-1))*w.L+c;auto s=w.ciel[q];h[c]+=k[i]*w.sol[q];r[c]+=k[i]*((s>>11)<<3);g[c]+=k[i]*((s>>5&63)<<2);b[c]+=k[i]*((s&31)<<3); } }
                for (int x=0;x<n;x++) {
                    float wx=v.ox+(x+.5f)*v.m,lx=(wx-w.x0)/w.pas-.5f;int c=int(std::floor(lx));if (c<1 || c>=w.L-3 || l<1 || l>=w.H-3) { o[x]=0xFF000000|p.eau;continue; }
                    float q[4],H=0,R=0,G=0,B=0;poids(lx-c,q);for (int i=0;i<4;i++) { int j=c-1+i;H+=q[i]*h[j];R+=q[i]*r[j];G+=q[i]*g[j];B+=q[i]*b[j]; }
                    float mer=std::clamp(.5f-H*.3f,0.f,1.f);
                    if (ciel) { float gr=0;if (v.m<3) { int e=mer>.5f ? 0 : G>R+6 ? 13 : 5;gr=(float(hasard(int(std::floor(wx/1.3f)),int(std::floor(wy/1.3f)))&255)/127.5f-1)*e*.6f+(float(hasard(int(std::floor(wx/6.f)),int(std::floor(wy/6.f)))&255)/127.5f-1)*e*.5f; }
                        o[x]=0xFF000000|uint32_t(std::clamp(R+gr,0.f,255.f))<<16|uint32_t(std::clamp(G+gr,0.f,255.f))<<8|uint32_t(std::clamp(B+gr,0.f,255.f)); }
                    else o[x]=melange(melange(p.terre,p.vert,(G-R-4)/9),p.eau,mer);
                }
            }
        };
        std::thread t(bande,0,n/2);bande(n/2,n);t.join();
    }
    static uint32_t toit(const Bloc& b) { static const uint32_t c[]{0xB9B4AA,0xC9C5BC,0x9FA3A6,0xD6D2C8,0x8D9094,0xA98A72,0xB79A80,0xC2BBAE},t[]{0xC7CBD0,0xA8AEB5,0xDADDE0,0x8E979F};return b.h>22 ? t[b.graine%4] : c[b.graine%8]; }
public:
    // shortcut: tout est repeint quand la voiture a fait 60 m (0,3 s sur un fil à part), à découper en carreaux si ça se voit à très grande vitesse.
    static std::shared_ptr<Plaque> peindre(const Monde& w,const std::vector<Troncon>& t,Lieu c,int style,bool nuit) {
        using namespace Gdiplus;auto o=std::make_shared<Plaque>();o->centre=c;o->style=style;o->nuit=nuit;o->blocs=w.blocs(c,style==VUE3D ? 620.f : 480.f,t);const auto& p=palette(style,nuit);const bool ciel=style==SATELLITE || style==VUE3D;
        const struct { float m;int n; } tailles[]{{.25f,1800},{.8f,1800},{4,1400}};
        for (int k=0;k<3;k++) {
            auto& v=o->v[k];v.m=tailles[k].m;v.n=tailles[k].n;v.ox=c.x-v.n*v.m/2;v.oy=c.y+v.n*v.m/2;v.px.resize(size_t(v.n)*v.n);terrain(w,v,style,p);
            Bitmap im(v.n,v.n,v.n*4,PixelFormat32bppRGB,(BYTE*)v.px.data());Graphics g(&im);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHalf);
            auto X=[&](float x) { return (x-v.ox)/v.m; };auto Y=[&](float y) { return (v.oy-y)/v.m; };float R=v.n*v.m/2+40;
            if (k<2) {
                // Ombre des immeubles d'abord, sous les routes et les toits.
                if (ciel) { SolidBrush s(C(nuit ? 60 : 95,8,12,18));for (auto& b:o->blocs) { float d=min(b.h,60.f)*.45f;PointF q[]{{X(b.x0),Y(b.y0)},{X(b.x0),Y(b.y1)},{X(b.x0+d),Y(b.y1+d)},{X(b.x1+d),Y(b.y1+d)},{X(b.x1+d),Y(b.y0+d)},{X(b.x1),Y(b.y0)}};g.FillPolygon(&s,q,6); } }
                std::map<int,GraphicsPath*> cl;
                for (auto& s:t) { if (min(std::fabs(s.a.x-c.x),std::fabs(s.b.x-c.x))>R || min(std::fabs(s.a.y-c.y),std::fabs(s.b.y-c.y))>R) continue;
                    int e=int(std::lround(max(4.5f,s.large*p.large)*2));if (s.large>5.2f) e+=1000;auto& f=cl[e];if (!f) f=new GraphicsPath(FillModeWinding);f->StartFigure();f->AddLine(X(s.a.x),Y(s.a.y),X(s.b.x),Y(s.b.y)); }
                for (int passe=0;passe<2;passe++) for (auto& [e,f]:cl) { float l=(e%1000)*.5f;Pen q(col(passe ? (e>=1000 ? p.grande : p.route) : p.routeBord,ciel && passe ? 215 : 255),max(1.2f,(l+(passe ? 0.f : 2.4f))/v.m));q.SetStartCap(LineCapRound);q.SetEndCap(LineCapRound);g.DrawPath(&q,f); }
                for (auto& [e,f]:cl) delete f;
                if (style!=VUE3D) for (auto& b:o->blocs) { RectF q(X(b.x0),Y(b.y1),(b.x1-b.x0)/v.m,(b.y1-b.y0)/v.m);SolidBrush s(col(ciel ? melange(toit(b),0x0A1020,nuit ? .72f : 0) : p.bati));Pen z(col(ciel ? melange(toit(b),0x202428,nuit ? .85f : .35f) : p.batiBord),max(1.f,.7f/v.m));g.FillRectangle(&s,q);g.DrawRectangle(&z,q); }
            }
            g.Flush(FlushIntentionSync);
            if (ciel && nuit) for (auto& q:v.px) { int r=(q>>16)&255,gg=(q>>8)&255,b=q&255;bool lampe=r>150 && r>b+45;if (!lampe) q=0xFF000000|(r*70>>8)<<16|(gg*82>>8)<<8|(b*112>>8); }
        }
        return o;
    }
    static uint32_t facade(const Bloc& b) { return toit(b); }
};
