#pragma once
#include <windows.h>
#include <algorithm>
#include <cstddef>
#include <tuple>
using std::min;using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <memory>
#include <string>
#include "monde.h"
#include "curseurs.h"
// Le cockpit, dans les unités de la maquette validée : 1440 x 660.
constexpr float CockpitL=1440,CockpitH=660;
constexpr float LoupeAuto=1.5f;   // le compteur de la voiture est petit à l'écran : ses textes sont toujours grossis au plus. L'afficheur agrandi règle la sienne.
enum { GPS,RADIO,CONTACTS,CONDUITE,OBD,AUDIO,AFFICHAGE,ACCUEIL };   // les onglets dans leur ordre, puis l'écran de démarrage
constexpr int NbOnglets=ACCUEIL;
struct Rang { std::wstring titre,note,droite;uint32_t photo=0,teinte=0; };   // teinte : couleur du texte de droite, 0 pour l'habituelle
// etat : 0 rien, 1 on appelle le joueur, 2 ça sonne chez l'autre, 3 en communication.
struct Coup { int etat=0,sel=0;std::wstring nom,statut;uint32_t photo=0; };
constexpr uint32_t Decrocher=0xEBAF5E1D,Raccrocher=0x9514C51E,Inconnu=0x9C175ED9;
// Un point de la carte du jeu : son icône, sa couleur, et celle de sa pastille (0 : pas de pastille).
struct Balise { uint32_t icone=0;float x=0,y=0;uint32_t teinte=0xFFFFFF,fond=0; };
enum { CENTRE,PLEIN,GAUCHE,DROITE };
// Subwoofer++, s'il est installé : les deux voies de 0 à 1, le niveau en dB et l'écart de calage en ms, NAN tant qu'ils ne sont pas mesurés.
struct Basses { bool la=false,marche=false;float g=0,d=0,db=NAN,ecart=NAN; };
constexpr float PasRevision=2000;
struct Etat {
    int page=GPS,mode=1,sel=0,forme=1,style=ORIGINAL,dispo=PLEIN,curseur=0;uint32_t perso=0,plan=0;std::wstring media;Coup coup;float ratio=.46f;uint32_t accent=0xFFE3123B;bool ouvert=false,relief=true,grands=true,mph=false,fini=false,grand=false;   // grand : l'afficheur agrandi (HUD), et non le compteur de la voiture ; fini : le mod dessine aussi l'encadrement, car l'écran est le sien
   
    float tours=0,vitesse=0,vmax=320,essence=1,huile=20,eau=20,temp=20,km=0,limite=0,avance=0,x=0,y=0,cap=0,zoom=1,zoomVu=0,reste=0;int heure=0,minute=0;
    float regul=0;   // vitesse gardée par le régulateur, en km/h, 0 s'il est coupé
    int clign=0,pneus=0,feux=0;   // clign : clignotants allumés en ce moment, 1 à gauche, 2 à droite ; pneus crevés : une puissance de 2 par roue, dans l'ordre de Roues ; feux : phares cassés, 1 à gauche, 2 à droite
    bool marche=true,moyen=false;float conso=-1,moyenne=-1,portee=-1,revision=2000;   // marche : moteur en route ; moyen : montrer la consommation moyenne plutôt que celle du moment ; litres aux 100 km et kilomètres d'autonomie, -1 si inconnus ; revision : kilomètres avant la prochaine
    bool egal=false,icoSub=true,razRev=false,sonPorte=true;std::vector<float> eq,spectre;   // egal : l'égaliseur est ouvert, sel est alors sa bande ; eq en dB ; spectre de 0 à 1 ; razRev : raz concerne la révision, et non les kilomètres
    bool frein=false;int phares=0,porte=0;   // phares : 0 éteints, 1 croisement, 2 route ; porte : une puissance de 2 par ouvrant, dans l'ordre de Ouvrants
    int cadran=0;   // 0 : le compte-tours rond au milieu ; 1 : deux cadrans le long des bords, régime à gauche et vitesse à droite ; 2 : deux grands ronds ; 3 : deux cadrans anguleux, vitesse à gauche et régime à droite. Une voiture à trois écrans garde ses ronds.
    float raz=-1;   // remise à zéro des kilomètres : les secondes qui restent à tenir CARRÉ, 8 tant qu'il n'est pas tenu, 0 quand c'est fait, -1 sinon
    int moteur=0,defaut=0;   // voyant moteur : 0 éteint, 1 orange (abîmé), 2 rouge (hors service) ; defaut : le message, de même, 3 pneu crevé, 4 phare cassé, tant que le joueur ne l'a pas fermé
    std::wstring rapport=L"P",marque,modele,rue,rueSuite;std::vector<Rang> rangs;std::vector<Lieu> route,bord;std::vector<Balise> points;   // bord : contour du compteur, de 0 à 1
    float ch=0;std::vector<int> courbe;   // banc de puissance : les chevaux du moment (-1 : illisibles), et ceux mesurés à fond, un nombre par tranche de 250 tr/min
    float opacite=1,loupe=LoupeAuto;int sens=1;Basses basses;   // opacite : celle de l'afficheur agrandi ; loupe : de combien grossir ce qu'il contient, de 1 à 1,5, quand il est réduit ; sens : la flèche qui a changé le dernier réglage
    std::vector<float> trois;   // trois écrans : les deux ronds (x, y, rayon), puis la place libre de l'écran central (gauche, haut, droite, bas), de 0 à 1 ; bord est alors le contour de l'écran central
};
struct Vue { int l=0,h=0;std::vector<uint8_t> rgba; };
struct Replique { std::wstring qui,texte; };
// Le numéro que le jeu donne à un nom d'icône.
constexpr uint32_t joaat(const char* s) { uint32_t h=0;for (;*s;s++) { h+=uint8_t(*s);h+=h<<10;h^=h>>6; }h+=h<<3;h^=h>>11;return h+(h<<15); }
static_assert(joaat("blip_house")==0x9386A142);
constexpr uint32_t Fond=joaat("blip_location_bg"),Repere=joaat("blip_waypoint"),Musique=joaat("blip_caption_music");
// « ÜBERMACHT » devient blip_vehicle_brand_ubermacht. Deux noms sont écrits autrement dans les images du jeu.
inline uint32_t logo(const std::wstring& marque) {
    std::string n="blip_vehicle_brand_";for (wchar_t c:marque) { if (c>=L'A' && c<=L'Z') c+=32;if (c==L'Ü' || c==L'ü') c=L'u';if (c==L'Ö' || c==L'ö') c=L'o';n+=c>=L'a' && c<=L'z' ? char(c) : '_'; }
    if (n.find("gallivanter")!=n.npos) n="blip_vehicle_brand_galivanter";if (n=="blip_vehicle_brand_annis") n+="_alt";return joaat(n.c_str());
}
// L'icône 3D d'une voiture, vue de derrière en relief, vue du dessus à plat. cle : le modèle, comme le script l'écrit (« 0x… » en majuscules).
inline uint32_t iconeVoiture(const std::string& cle,bool relief=true) { return joaat((std::string(relief ? "vc_auto_" : "vc_plan_")+cle).c_str()); }
// L'afficheur agrandi : toujours le même rectangle aux bords arrondis, quelle que soit la voiture. Sa hauteur est GRAND dans le script.
inline Etat agrandi(Etat e) {
    constexpr float H=.38f,r=.045f;e.grand=true;e.loupe=1;e.forme=6;e.ratio=H;e.fini=true;e.bord.clear();e.trois.clear();
    for (int c=0;c<4;c++) for (int i=0;i<=6;i++) { float a=(180+c*90+i*15)*.0174533f,x=c==1 || c==2 ? 1-r : r,y=c>1 ? 1-r/H : r/H;e.bord.push_back({x+std::cos(a)*r,y+std::sin(a)*r/H}); }
    return e;
}
// L'afficheur réduit grossit ce qu'il contient : jusqu'à 1,5 fois, les textes gardent la taille qu'ils ont à 80 % (0,44 de l'écran). Par pas de 5 %, pour ne pas repeindre le cadran à chaque image.
inline float loupe(float large) { return std::round(std::clamp(.44f/max(large,.01f),1.f,1.5f)*20)/20; }
inline bool nuit(const Etat& e) { return e.heure<6 || e.heure>=20; }
class Dessin {
public:
    static constexpr uint32_t LogoBt=1;
private:
    ULONG_PTR jeton{};std::unique_ptr<Gdiplus::FontFamily> police,sans;   // sans : la police des panneaux de guidage
    using G=Gdiplus::Graphics;using C=Gdiplus::Color;
    static C col(uint32_t c,int a=-1) { return C(a<0 ? c>>24 : a,(c>>16)&255,(c>>8)&255,c&255); }
    static constexpr float Large=1200;   // le fond déborde du dessin : le cadre de la voiture peut être plus haut ou plus large
    static constexpr uint32_t Blanc=0xFFFFFFFF,Gris=0xFFAEB5BE,Rouge=0xFFFF3B30,Vert=0xFF35C759,Rose=0xFFFF4FA3,Bleu=0xFF2F8CFF;
    Guide guide;
    bool voit=false;   // l'afficheur agrandi laisse voir le jeu
    static uint32_t pale(const Etat& e) { return e.grand && e.opacite<1 ? 0xFFDDE2E8 : 0xFF8D949D; }   // un gris foncé ne se lit plus à travers le jeu
    // Afficheur réduit : combien grossit une chose qui a la place d'aller jusqu'à `maxi`. 1 partout ailleurs.
    static float ampli(const Etat& e,float maxi) { return 1+(e.loupe-1)*2*(maxi-1); }
    static void grossir(G& g,float x,float y,float k) { if (k!=1) g.TranslateTransform(x,y),g.ScaleTransform(k,k),g.TranslateTransform(-x,-y); }   // autour de (x, y)
    // al : 0 gauche, 1 centre, 2 droite
    void ecrire(G& g,const std::wstring& t,float x,float y,float s,uint32_t c=Blanc,int al=1,bool gras=false,float larg=0) {
        // À travers le jeu, un gris ou un trait fin se perd sur une route claire : les gris montent presque au blanc, les petits textes sont gras.
        if (voit) { const int r=c>>16&255,v=c>>8&255,b=c&255,h=max(r,max(v,b));if (h>0x7F && h<0xE6 && h-min(r,min(v,b))<30) c=(c&0xFF000000)|0xE6EAEF;gras|=s<=17; }
        using namespace Gdiplus;Font f(police.get(),s,gras ? FontStyleBold : FontStyleRegular,UnitPixel);StringFormat o(StringFormat::GenericTypographic());
        o.SetAlignment(al==0 ? StringAlignmentNear : al==1 ? StringAlignmentCenter : StringAlignmentFar);o.SetLineAlignment(StringAlignmentCenter);o.SetFormatFlags(o.GetFormatFlags()|StringFormatFlagsNoWrap);o.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush b(col(c));if (larg<=0) { g.DrawString(t.c_str(),-1,&f,PointF(x,y),&o,&b);return; }
        g.DrawString(t.c_str(),-1,&f,RectF(al==0 ? x : al==1 ? x-larg/2 : x-larg,y-s,larg,2*s),&o,&b);
    }
    static void arrondi(Gdiplus::GraphicsPath& p,float x,float y,float w,float h,float r) { p.AddArc(x,y,2*r,2*r,180,90);p.AddArc(x+w-2*r,y,2*r,2*r,270,90);p.AddArc(x+w-2*r,y+h-2*r,2*r,2*r,0,90);p.AddArc(x,y+h-2*r,2*r,2*r,90,90);p.CloseFigure(); }
    static void boite(G& g,float x,float y,float w,float h,float r,C fond,C bord=C(0,0,0,0),float e=2) { Gdiplus::GraphicsPath p;arrondi(p,x,y,w,h,r);Gdiplus::SolidBrush b(fond);g.FillPath(&b,&p);if (bord.GetA()) { Gdiplus::Pen q(bord,e);g.DrawPath(&q,&p); } }
    static void plein(G& g,float x,float y,float w,float h,uint32_t c,int a=-1) { Gdiplus::SolidBrush b(col(c,a));g.FillRectangle(&b,x,y,w,h); }
    static void rond(G& g,float x,float y,float r,C fond,C bord=C(0,0,0,0),float e=2) { Gdiplus::SolidBrush b(fond);g.FillEllipse(&b,x-r,y-r,2*r,2*r);if (bord.GetA()) { Gdiplus::Pen p(bord,e);g.DrawEllipse(&p,x-r,y-r,2*r,2*r); } }
    static void forme(Gdiplus::GraphicsPath& p,float k) {
        Gdiplus::PointF d(150-k,70-k);auto quad=[&](float cx,float cy,float x,float y) { Gdiplus::PointF f(x,y),a(d.X+(cx-d.X)*2/3,d.Y+(cy-d.Y)*2/3),b(x+(cx-x)*2/3,y+(cy-y)*2/3);p.AddBezier(d,a,b,f);d=f; };
        quad(720,18-k,1290+k,70-k);quad(1385+k,84-k,1408+k,190);quad(1418+k,400,1330+k,520+k);quad(1296+k,562+k,1210,566+k);p.AddLine(1210.f,566+k,230.f,566+k);d={230,566+k};quad(144-k,562+k,110-k,520+k);quad(22-k,400,32-k,190);quad(55-k,84-k,150-k,70-k);p.CloseFigure();
    }
    // Le contour du compteur de la voiture. 0 cadre Audi, 1 arrondi, 2 casquette, 3 deux ronds, 4 ovale, 5 rectangle. H : hauteur du cadre pour 1440 de large.
    static void contour(Gdiplus::GraphicsPath& p,const std::vector<Lieu>& bord,int f,float H,float r) {
        using namespace Gdiplus;const float L=CockpitL-2*r,B=H-2*r;
        if (f==6 && bord.size()>2) { std::vector<PointF> q;for (auto& b:bord) q.push_back({r+b.x*L,r+b.y*B});p.AddPolygon(q.data(),int(q.size()));return; }
        if (f==0) { GraphicsPath q;forme(q,26-r);RectF b;q.GetBounds(&b);Matrix m;m.Translate(r,r);m.Scale(L/b.Width,B/b.Height);m.Translate(-b.X,-b.Y);q.Transform(&m);p.AddPath(&q,FALSE); }
        else if (f==2) { float h=B*.42f,c=B*.1f;p.AddBezier(r,r+h,r+L*.05f,r+B*.05f,r+L*.24f,r,r+L/2,r);p.AddBezier(r+L/2,r,r+L*.76f,r,r+L*.95f,r+B*.05f,r+L,r+h);p.AddArc(r+L-2*c,r+B-2*c,2*c,2*c,0.f,90.f);p.AddArc(r,r+B-2*c,2*c,2*c,90.f,90.f);p.CloseFigure(); }
        else if (f==3) { float R=min(B/2,L*.24f),y=H/2;p.SetFillMode(FillModeWinding);p.AddEllipse(r,y-R,2*R,2*R);p.AddEllipse(r+L-2*R,y-R,2*R,2*R);p.AddRectangle(RectF(r+R,y-R*.93f,L-2*R,R*1.86f)); }
        else if (f==4) p.AddEllipse(r,r,L,B);
        else arrondi(p,r,r,L,B,f==5 ? 12.f : B*.2f);
    }
    // --- La carte. `cx` : son milieu ; `r0`..`r1` : la bande de l'écran qu'elle occupe, selon la disposition.
    struct Camera {
        float ca,sa,ech,cx,x,y;bool relief;
        Camera(const Etat& e,float c) : ca(std::cos(e.cap*3.14159265f/180)),sa(std::sin(e.cap*3.14159265f/180)),ech(2.2f*e.zoom),cx(c),x(e.x),y(e.y),relief(e.relief || e.style==VUE3D) {}   // cap du jeu : 0 = nord, positif vers la gauche ; 2,2 unités par mètre, comme la mini-carte
        Gdiplus::PointF tourne(Lieu p) const { float dx=p.x-x,dy=p.y-y;return {(dx*ca+dy*sa)*ech,(-dx*sa+dy*ca)*ech}; }
        // z : hauteur en mètres. L'œil est à 134 unités du sol, d'où la pente du sol à l'écran.
        Gdiplus::PointF ecran(Gdiplus::PointF p,float z=0) const { if (!relief) return {cx+p.X*.8f,372-p.Y*.8f};float k=700/(p.Y+400);return {cx+p.X*k*1.25f,150+168*k-1.25f*k*z*ech}; }
    };
    // Le sol, point par point : chaque point de l'écran va chercher sa couleur dans la carte peinte d'avance.
    void sol(Gdiplus::Bitmap& im,const Plaque& p,const Camera& c,float r0,float r1) const {
        using namespace Gdiplus;BitmapData d;Rect r(0,0,int(im.GetWidth()),int(im.GetHeight()));if (im.LockBits(&r,ImageLockModeWrite,PixelFormat32bppRGB,&d)!=Ok) return;const auto& pal=palette(p.style,p.nuit);
        const float inv=1/unite;int x0=std::clamp(int((r0-origX)*unite)-1,0,r.Width),x1=std::clamp(int((r1-origX)*unite)+2,0,r.Width);const uint32_t loin=melange(0,pal.eau,1);
        auto bande=[&](int de,int a) {
            for (int j=de;j<a;j++) {
                auto o=(uint32_t*)((uint8_t*)d.Scan0+j*d.Stride);float v=origY+(j+.5f)*inv,k=1,X,Y,pasX,brume=0;
                if (c.relief) { k=(v-150)/168;if (k<.1f) { std::fill(o+x0,o+x1,melange(pal.ciel,pal.brume,(v+60)/220));continue; }Y=700/k-400;X=(origX+(x0+.5f)*inv-c.cx)/(1.25f*k);pasX=inv/(1.25f*k);brume=std::clamp((.62f-k)/.42f,0.f,1.f);brume*=brume; }
                else { Y=(372-v)/.8f;X=(origX+(x0+.5f)*inv-c.cx)/.8f;pasX=inv/.8f; }
                float wx=c.x+(X*c.ca-Y*c.sa)/c.ech,wy=c.y+(X*c.sa+Y*c.ca)/c.ech,ax=pasX*c.ca/c.ech,ay=pasX*c.sa/c.ech,fin=pasX/c.ech;int kb=int(brume*256),n0=fin<.6f ? 0 : fin<2.2f ? 1 : 2;const uint32_t br=0xFF000000|pal.brume;
                for (int i=x0;i<x1;i++,wx+=ax,wy+=ay) {
                    int n=n0;while (n<3 && !p.v[n].dedans(wx,wy)) n++;uint32_t q=loin;
                    if (n<3) {
                        auto& t=p.v[n];float fx=(wx-t.ox)/t.m-.5f,fy=(t.oy-wy)/t.m-.5f;int X8=int(fx*256),Y8=int(fy*256);const uint32_t* s=&t.px[size_t(Y8>>8)*t.n+(X8>>8)];uint32_t u=X8&255,w=Y8&255;
                        auto mix=[](uint32_t a,uint32_t b,uint32_t f) { uint32_t g=256-f;return (((a&0xFF00FF)*g+(b&0xFF00FF)*f)>>8&0xFF00FF)|(((a>>8&0xFF)*g+(b>>8&0xFF)*f)&0xFF00); };q=mix(mix(s[0],s[1],u),mix(s[t.n],s[t.n+1],u),w);
                    }
                    if (kb) { uint32_t g=256-kb;q=(((q&0xFF00FF)*g+(br&0xFF00FF)*kb)>>8&0xFF00FF)|(((q>>8&0xFF)*g+(br>>8&0xFF)*kb)&0xFF00); }
                    o[i]=0xFF000000|q;
                }
            }
        };
        std::thread t(bande,0,r.Height/2);bande(r.Height/2,r.Height);t.join();im.UnlockBits(&d);
    }
    void itineraire(G& g,const Etat& e,const Camera& k,const Palette& p,int a) const {
        using namespace Gdiplus;const auto r=arrondir(e.route);if (r.size()<2) return;const bool jeu=e.style==ORIGINAL;float l=e.style==WAZE ? 9.f : jeu ? 7.5f : 7.f;GraphicsPath b(FillModeWinding),d(FillModeWinding),b0(FillModeWinding),d0(FillModeWinding);const auto [ici,n,fait_]=avancement(r,{e.x,e.y});
        // Un ruban d'un seul tenant : deux morceaux voisins partagent leurs deux coins, donc ni marche ni trou dans les virages.
        auto ruban=[&](GraphicsPath& c,const std::vector<Lieu>& s,float large) {
            const float pres=k.relief ? -230.f : -330.f,loin=k.relief ? 2600.f : 420.f,h=large*k.ech/2;std::vector<PointF> q;for (auto& z:s) { const auto t=k.tourne(z);if (q.empty() || std::hypot(t.X-q.back().X,t.Y-q.back().Y)>.05f) q.push_back(t); }if (q.size()<2) return;
            auto cote=[&](size_t i) { PointF o(0,0);for (size_t j:{i ? i-1 : 0,min(i,q.size()-2)}) { const float x=q[j+1].X-q[j].X,y=q[j+1].Y-q[j].Y,m=std::hypot(x,y);o.X-=y/m;o.Y+=x/m; }const float m=max(o.X*o.X+o.Y*o.Y,1.f);return PointF(o.X*2*h/m,o.Y*2*h/m); };
            PointF no=cote(0);for (size_t i=0;i+1<q.size();i++) {
                PointF u=q[i],v=q[i+1],nu=no,nv=cote(i+1);no=nv;if ((u.Y<pres && v.Y<pres) || (u.Y>loin && v.Y>loin)) continue;
                if (u.Y<pres) u=PointF(u.X+(v.X-u.X)*(pres-u.Y)/(v.Y-u.Y),pres);else if (v.Y<pres) v=PointF(v.X+(u.X-v.X)*(pres-v.Y)/(u.Y-v.Y),pres);
                auto pt=[&](PointF a,PointF d,float f) { return k.ecran({a.X+d.X*f,max(a.Y+d.Y*f,pres)}); };PointF s[]{pt(u,nu,1),pt(v,nv,1),pt(v,nv,-1),pt(u,nu,-1)};
                float aire=0;for (int j=0;j<4;j++) aire+=s[j].X*s[(j+1)%4].Y-s[(j+1)%4].X*s[j].Y;if (aire<0) std::swap(s[1],s[3]);c.AddPolygon(s,4);   // même sens pour tous : sinon deux morceaux qui se croisent se trouent
            }
        };
        std::vector<Lieu> fait(r.begin(),r.begin()+n+1),reste{ici};fait.push_back(ici);reste.insert(reste.end(),r.begin()+n+1,r.end());
        for (auto [x,y,s]:{std::tuple(&b0,&d0,&fait),std::tuple(&b,&d,&reste)}) { if (p.itin!=p.itinBord) ruban(*x,*s,l+(jeu ? 3.f : 2.6f));ruban(*y,*s,l); }
        // Au loin, couché sur le sol, le ruban ne ferait plus qu'un cheveu : un trait d'épaisseur fixe le tient lisible jusqu'à l'horizon.
        if (k.relief && a==255) {
            GraphicsPath f;std::vector<PointF> s;auto fin=[&] { if (s.size()>1) f.StartFigure(),f.AddLines(s.data(),INT(s.size()));s.clear(); };
            for (size_t i=n+1;i<r.size();i++) { const auto q=k.tourne(r[i]);if (q.Y>260 && q.Y<4500) s.push_back(k.ecran(q));else fin(); }fin();
            for (auto [c,w]:{std::pair(p.itinBord,7.5f),std::pair(p.itin,4.5f)}) { Pen t(col(c,255),w);t.SetLineJoin(LineJoinRound);t.SetStartCap(LineCapRound);t.SetEndCap(LineCapRound);g.DrawPath(&t,&f); }
        }
        // Derrière la voiture, le trait déjà parcouru s'efface en fondu.
        if (auto o=k.tourne(ici);o.Y>-230 && !jeu) { const auto q=k.ecran(o);const float rx=66,ry=k.relief ? 56.f : 66.f;for (auto [f,c]:{std::pair(&b0,p.itinBord),std::pair(&d0,p.itin)}) { GraphicsPath o;o.AddEllipse(q.X-rx,q.Y-ry,2*rx,2*ry);PathGradientBrush h(&o);h.SetCenterPoint(q);h.SetCenterColor(col(c,a));C z=col(c,0);int un=1;h.SetSurroundColors(&z,&un);g.FillPath(&h,f); } }
        SolidBrush s(col(p.itinBord,a)),t(col(p.itin,a));
        if (auto o=k.tourne(ici);jeu && o.Y>-230) {   // comme la mini-carte : le trait naît doucement devant la voiture
            const auto q=k.ecran(o);const float rx=96,ry=k.relief ? 84.f : 96.f;GraphicsPath w0;w0.AddEllipse(q.X-rx,q.Y-ry,2*rx,2*ry);auto z=g.Save();g.SetClip(&w0,CombineModeIntersect);
            for (auto [f,c]:{std::pair(&b,p.itinBord),std::pair(&d,p.itin)}) { PathGradientBrush h(&w0);h.SetCenterPoint(q);h.SetCenterColor(col(c,0));C w=col(c,a);int un=1;h.SetSurroundColors(&w,&un);g.FillPath(&h,f); }g.Restore(z);z=g.Save();g.SetClip(&w0,CombineModeExclude);g.FillPath(&s,&b);g.FillPath(&t,&d);g.Restore(z);return;
        }
        g.FillPath(&s,&b);g.FillPath(&t,&d);
    }
    // Les immeubles en volume, du plus loin au plus près. Autour de la voiture ils s'aplatissent, pour ne jamais la cacher.
    void immeubles(G& g,const Plaque& pl,const Camera& k,float r0,float r1) const {
        using namespace Gdiplus;const auto& p=palette(pl.style,pl.nuit);const bool mini=pl.style==ORIGINAL;struct V { float y;const Bloc* b; };std::vector<V> o;
        for (auto& b:pl.blocs) { auto c=k.tourne({(b.x0+b.x1)/2,(b.y0+b.y1)/2});if (c.Y<-190 || c.Y>1350) continue;float x=k.ecran(c).X;if (x<r0-160 || x>r1+160) continue;o.push_back({c.Y,&b}); }
        std::sort(o.begin(),o.end(),[](const V& a,const V& b) { return a.y>b.y; });
        for (auto& v:o) {
            auto& b=*v.b;PointF s[]{k.tourne({b.x0,b.y0}),k.tourne({b.x1,b.y0}),k.tourne({b.x1,b.y1}),k.tourne({b.x0,b.y1})},h[4],t[4];float z=mini ? min(b.h,4.5f) : b.h*std::clamp((v.y+70)/300,.1f,1.f),br=std::clamp((v.y-420)/930,0.f,1.f);br*=br;
            for (int i=0;i<4;i++) { s[i].Y=max(s[i].Y,-330.f);h[i]=k.ecran(s[i],z);t[i]=k.ecran(s[i]); }
            uint32_t base=mini ? p.bati : pl.nuit ? melange(Atelier::facade(b),0x101a2c,.72f) : Atelier::facade(b);
            for (int i=0;i<4;i++) {
                int j=(i+1)%4;float ex=s[j].X-s[i].X,ey=s[j].Y-s[i].Y,mx=(s[i].X+s[j].X)/2,my=(s[i].Y+s[j].Y)/2,nx=ey,ny=-ex;if (nx*-mx+ny*(-400-my)<=0) continue;
                float l=std::hypot(nx,ny)+.01f,jour=.60f+.22f*(nx/l);uint32_t c=melange(melange(0x0C1118,base,mini ? .8f : jour),p.brume,br);PointF q[]{t[i],t[j],h[j],h[i]};SolidBrush f(col(c));g.FillPolygon(&f,q,4);
                // Les étages, seulement là où on peut les voir.
                float haut=t[i].Y-h[i].Y;int n=int(b.h/4);if (!mini && haut>16 && n>1 && v.y<700) { n=min(n,int(haut/5));Pen e(col(pl.nuit && b.graine%3 ? melange(c,0xFFD890,.42f) : melange(c,0x0C1118,.28f)),1.1f);for (int a=1;a<n;a++) { float w=float(a)/n;g.DrawLine(&e,t[i].X+(h[i].X-t[i].X)*w,t[i].Y+(h[i].Y-t[i].Y)*w,t[j].X+(h[j].X-t[j].X)*w,t[j].Y+(h[j].Y-t[j].Y)*w); } }
            }
            SolidBrush f(col(melange(melange(base,0xFFFFFF,mini ? .04f : pl.nuit ? .06f : .16f),p.brume,br)));g.FillPolygon(&f,h,4);if (mini) { Pen q(col(melange(p.batiBord,p.brume,br)),1.2f);g.DrawPolygon(&q,h,4); }
        }
    }
    // Une icône du jeu, teintée comme sur sa carte. Faux si elle n'est pas dans le fichier.
    bool icone(G& g,uint32_t nom,float x,float y,float t,uint32_t teinte=0xFFFFFF) {
        using namespace Gdiplus;if (!monde) return false;auto cle=uint64_t(nom)<<32|teinte;auto i=dessins.find(cle);
        if (i==dessins.end()) {
            std::unique_ptr<Bitmap> b;auto f=monde->icones.find(nom);if (dessins.size()>400) dessins.clear();
            if (f!=monde->icones.end()) if (auto s=SHCreateMemStream(f->second.data(),UINT(f->second.size()))) {
                { Bitmap o(s);int l=int(o.GetWidth()),h=int(o.GetHeight());if (o.GetLastStatus()==Ok && l>0 && h>0) { b=std::make_unique<Bitmap>(l,h,PixelFormat32bppPARGB);G q(b.get());ColorMatrix m{};m.m[0][0]=((teinte>>16)&255)/255.f;m.m[1][1]=((teinte>>8)&255)/255.f;m.m[2][2]=(teinte&255)/255.f;m.m[3][3]=m.m[4][4]=1;ImageAttributes a;a.SetColorMatrix(&m);q.DrawImage(&o,Rect(0,0,l,h),0,0,l,h,UnitPixel,&a); } }s->Release();
            }
            i=dessins.emplace(cle,std::move(b)).first;
        }
        if (!i->second) return false;float l=float(i->second->GetWidth()),h=float(i->second->GetHeight()),k=t/max(l,h);g.DrawImage(i->second.get(),RectF(x-l*k/2,y-h*k/2,l*k,h*k));return true;
    }
    void points(G& g,const Etat& e,const Camera& k,float r0,float r1,bool clair) {
        using namespace Gdiplus;struct V { float y;PointF q;const Balise* p; };std::vector<V> o;
        for (auto& p:e.points) { auto c=k.tourne({p.x,p.y});if (c.Y<(k.relief ? -200.f : -330.f) || c.Y>(k.relief ? 1100.f : 420.f)) continue;auto q=k.ecran(c);if (q.X>r0-20 && q.X<r1+20) o.push_back({c.Y,q,&p}); }
        std::sort(o.begin(),o.end(),[](const V& a,const V& b) { return a.y>b.y; });
        for (auto& v:o) { const float t=ampli(e,1.3f)*(k.relief ? std::clamp(38*std::sqrt(700/(v.y+400)/1.75f),19.f,42.f) : 32.f);if (clair && !v.p->fond) rond(g,v.q.X,v.q.Y,t*.64f,C(255,46,52,66),C(255,255,255,255),1.5f);if (v.p->fond) icone(g,Fond,v.q.X,v.q.Y,t*1.25f,v.p->fond);icone(g,v.p->icone,v.q.X,v.q.Y,v.p->fond || clair ? t*.86f : t,v.p->teinte); }
    }
    void carte(G& g,Gdiplus::Bitmap& im,const Etat& e,const Plaque* p,float cx,float r0,float r1) {
        using namespace Gdiplus;static const Plaque vide;if (!p) p=&vide;const auto& c=palette(p->style,p->nuit);Camera k(e,cx);
        g.Flush(FlushIntentionSync);sol(im,*p,k,r0,r1);
        auto m=g.Save();g.SetClip(RectF(r0,-Large,r1-r0,CockpitH+2*Large),CombineModeIntersect);
        if (p->style==ORIGINAL && k.relief) immeubles(g,*p,k,r0,r1);if (e.grand && e.opacite<1) g.Flush(FlushIntentionSync),noterFond(im,e);itineraire(g,e,k,c,255);if (p->style==VUE3D) { immeubles(g,*p,k,r0,r1);itineraire(g,e,k,c,95); }
        points(g,e,k,e.cadran && carte0>origX ? r0+70 : r0,e.cadran && carte1<origX+largeX ? r1-70 : r1,(c.terre&255)>160);   // pas d'icône à moitié fondue dans le noir
        if (!e.route.empty()) { auto q=k.tourne(e.route.back());if (q.Y>(k.relief ? -230.f : -330.f) && q.Y<(k.relief ? 2600.f : 420.f)) { auto s=k.ecran(q);if (const float z=ampli(e,1.3f);!icone(g,Repere,s.X,s.Y-16*z,46*z,c.itin)) { rond(g,s.X,s.Y-12,13,col(c.itin,255),C(255,11,12,14),3);rond(g,s.X,s.Y-12,4,C(255,255,255,255)); } } }
        auto q=k.ecran({0,0});float x=q.X,y=q.Y-14;
        grossir(g,x,y,ampli(e,1.3f));position(g,e,e.curseur,x,y,k.relief);
        g.Restore(m);if (e.grand && e.opacite<1) g.Flush(FlushIntentionSync),noterNet(im);
    }
    // La voiture sur la carte : 0 la flèche du style de carte, 1 à 10 les icônes au choix, 11 le modèle 3D de la voiture elle-même. L'image est gardée à la taille exacte de l'écran.
    std::unique_ptr<Gdiplus::Bitmap> repere;uint64_t repereCle=0;
    void position(G& g,const Etat& e,int n,float x,float y,bool relief,float taille=1) {
        using namespace Gdiplus;
        if (n>Curseur::Nombre) { if (icone(g,relief ? e.perso : e.plan,x,y,Curseur::Cote*taille)) return;n=0; }
        if (n>0) {
            Matrix m;g.GetTransform(&m);REAL r[6];m.GetElements(r);const int c=std::clamp(int(std::lround(Curseur::Cote*taille*r[0])),8,600);const uint64_t cle=uint64_t(e.accent&0xFFFFFF)<<20|uint64_t(c)<<8|n<<1|int(relief);
            if (!repere || cle!=repereCle) {
                const int G3=c*3;Bitmap b(G3,G3,PixelFormat32bppPARGB);{ G q(&b);q.SetSmoothingMode(SmoothingModeAntiAlias);q.TranslateTransform(G3/2.f,G3/2.f);const float z=G3/Curseur::Cote;q.ScaleTransform(z,z);Curseur(q,relief).peindre(n,e.accent); }
                repere=std::make_unique<Bitmap>(c,c,PixelFormat32bppPARGB);G q(repere.get());q.SetInterpolationMode(InterpolationModeHighQualityBicubic);q.SetPixelOffsetMode(PixelOffsetModeHighQuality);q.DrawImage(&b,Rect(0,0,c,c),0,0,G3,G3,UnitPixel);repereCle=cle;
            }
            PointF p(x,y);m.TransformPoints(&p);auto z=g.Save();g.ResetTransform();g.DrawImage(repere.get(),int(std::lround(p.X-c/2.f)),int(std::lround(p.Y-c/2.f)),c,c);g.Restore(z);return;
        }
        if (e.style==WAZE) { PointF f[]{{x,y-27},{x+21,y+20},{x,y+9},{x-21,y+20}};GraphicsPath a;a.AddPolygon(f,4);Pen o(C(90,20,30,50),13),b(C(255,255,255,255),8);o.SetLineJoin(LineJoinRound);b.SetLineJoin(LineJoinRound);SolidBrush s(col(0x33CCFF,255));g.DrawPath(&o,&a);g.DrawPath(&b,&a);g.FillPath(&s,&a); }
        else if (e.style==ORIGINAL) { rond(g,x,y,22,C(255,47,48,48),C(255,10,10,11),3);PointF f[]{{x,y-14},{x+11,y+11},{x,y+6},{x-11,y+11}};SolidBrush b(C(255,255,255,255));g.FillPolygon(&b,f,4); }
        else { rond(g,x,y,30,col(0x1A73E8,60));rond(g,x,y,20,C(255,255,255,255));rond(g,x,y,17,col(0x1A73E8,255));PointF f[]{{x,y-11},{x+8,y+8},{x,y+4},{x-8,y+8}};SolidBrush b(C(255,255,255,255));g.FillPolygon(&b,f,4); }
    }
    static void anneau(G& g,float x,float y,float r,uint32_t clair,uint32_t sombre) { using namespace Gdiplus;LinearGradientBrush b(PointF(x-r,y-r),PointF(x+r,y+r),C(0,0,0,0),C(0,0,0,0));C c[]{col(clair,255),col(sombre,255),col(melange(sombre,clair,.35f),255),col(sombre,255),col(clair,255)};REAL q[]{0,.38f,.55f,.7f,1};b.SetInterpolationColors(c,q,5);g.FillEllipse(&b,x-r,y-r,2*r,2*r); }
    static void creux(G& g,float x,float y,float r,C milieu,C bord) { using namespace Gdiplus;GraphicsPath p;p.AddEllipse(x-r,y-r,2*r,2*r);PathGradientBrush b(&p);b.SetCenterColor(milieu);b.SetCenterPoint(PointF(x,y-r*.25f));int n=1;b.SetSurroundColors(&bord,&n);g.FillPath(&b,&p); }
    // Où va chaque chose, selon le style du compteur, la disposition et la forme du cadre. g, d : bords du cadre à hauteur des cadrans.
public:
    struct Plan { float R=150,x1=720,y=372,xl=1099,yl=205,cx=720,autre=720,s=1,dy=0,g=0,d=1440,bas=0;float og=0,od=1440,hg=0,hd=1440; } pl;   // og, od : les bords libres d'INFOS OBD, plus haut et plus bas que les cadrans ; hg, hd : ceux des témoins et des onglets, tout en haut
private:
    // Le bas du creux que le contour fait dans l'écran entre xa et xb ; à défaut, le haut de l'écran. enBas : le haut du creux du bas.
    float sousCreux(const Etat& e,float xa,float xb,bool enBas=false) const {
        float h=enBas ? hautY-centreY : -centreY;if (e.forme!=6) return h;auto& b=e.bord;
        for (float x=xa;x<=xb;x+=20) { float u=(x-720)/largeX+.5f,y=enBas ? -1e9f : 1e9f;for (size_t i=0;i<b.size();i++) { auto p=b[i],q=b[(i+1)%b.size()];if ((p.x<=u)!=(q.x<=u)) { float v=(p.y+(u-p.x)/(q.x-p.x)*(q.y-p.y))*hautY-centreY;y=enBas ? max(y,v) : min(y,v); } }if (std::fabs(y)<1e8f) h=enBas ? min(h,y) : max(h,y); }
        return h;
    }
    // Les voitures aux ronds séparés ont trois écrans : un cadran dans chaque rond, tout le reste au milieu, dans 460 x 530 autour de (720, 301).
    static bool triple(const Etat& e) { return e.trois.size()==10 && e.fini && !e.grand; }
    static constexpr float CentreL=460,CentreM=301;
    static float lisere(const Etat& e) { return e.fini ? 24.f : 0.f; }   // la place prise par l'encadrement
    void placer(const Etat& e,bool gps) {
        const float f=lisere(e);pl=Plan();const float b0=720-largeX/2,b1=720+largeX/2;pl.g=b0+30+f;pl.d=b1-30-f;auto& b=e.bord;
        if (triple(e)) { float m=1,M=0;for (auto& p:b) m=min(m,p.x),M=max(M,p.x);carte0=origX+m*largeX-90;carte1=origX+M*largeX+90;pl.xl=910;pl.yl=170;return; }
        auto bords=[&](float y0,float y1,float& g,float& d) { if (e.forme==6) for (float y=y0;y<=y1;y+=40) { float v=(y+centreY)/hautY,m=1e9f,M=-1e9f;for (size_t i=0;i<b.size();i++) { auto p=b[i],q=b[(i+1)%b.size()];if ((p.y<=v)!=(q.y<=v)) { float x=(p.x+(v-p.y)/(q.y-p.y)*(q.x-p.x)-.5f)*largeX+720;m=min(m,x);M=max(M,x); } }if (m<M) g=max(g,m+12+f),d=min(d,M-12-f); } };
        pl.og=pl.g;pl.od=pl.d;bords(160,480,pl.g,pl.d);bords(150,630,pl.og,pl.od);pl.hg=b0+30+f;pl.hd=b1-30-f;
        pl.bas=sousCreux(e,480,960,true);carte0=b0;carte1=b1;
            if (e.cadran==2) {
                // Deux grands ronds, qui portent aussi les jauges. Entre les deux, une seule chose à la fois : la page, ou la voiture si une porte est ouverte.
                const float R0=min(largeX*.145f,285.f),L0=2*R0+20;const float h=max(sousCreux(e,pl.og,pl.og+L0),sousCreux(e,pl.od-L0,pl.od))+20+f*.5f,b=min(min(sousCreux(e,pl.og,pl.og+L0,true),sousCreux(e,pl.od-L0,pl.od,true))-20-f*.5f,650.f),R=min(R0,(b-h)/2-10),x0=pl.og+R+8,x1=pl.od-R-8,g0=x0+R+20,d0=x1-R-20;
                tient=R>=170 && d0-g0>=500;if (tient) {
                pl.R=R;pl.x1=x0;pl.y=(h+b)/2;pl.cx=pl.autre=720;pl.s=std::clamp((d0-g0)/690,.5f,1.f);const bool creuse=pl.bas<=632;pl.xl=g0+(creuse ? 30 : 50);pl.yl=creuse ? 470.f : 600.f;pl.hg=g0;pl.hd=d0;if (gps) carte0=g0-34,carte1=d0+34;pl.dy=std::clamp(sousCreux(e,g0,d0)+f*.6f-32,0.f,90.f);
                if (e.page==OBD) pl.s=1;return; }
            }
            if (e.cadran==1 || e.cadran==3) {
                // Deux cadrans le long des bords ; tout le milieu est libre, coupé en deux moitiés.
                lat.L=(e.grands ? 250.f : 215.f)*(e.cadran==3 ? 1.12f : 1.f)*ampli(e,1.06f);lat.g=pl.og;lat.d=pl.od;lat.h=max(sousCreux(e,lat.g,lat.g+lat.L),sousCreux(e,lat.d-lat.L,lat.d))+34+f*.5f;lat.b=min(min(sousCreux(e,lat.g,lat.g+lat.L,true),sousCreux(e,lat.d-lat.L,lat.d,true))-34-f*.5f,640.f);
                const float ec=e.cadran==3 ? 44.f : 16.f,g0=lat.g+lat.L+ec,d0=lat.d-lat.L-ec,l=min(720-g0,d0-720);tient=l>=400 && lat.b-lat.h>=(e.cadran==3 ? 420 : 330);if (tient) {
                lat.trace.clear();if (e.cadran==3) lat.angles();
                pl.R=0;pl.y=338;pl.s=std::clamp(l/640,.5f,1.f);const bool gauche=e.dispo==GAUCHE;pl.cx=720+(gauche ? -.5f : .5f)*l;pl.autre=1440-pl.cx;if (const float m=(lat.b-lat.h)/2;m>=225) pl.xl=e.cadran==3 ? lat.g+lat.L*.68f : lat.d-lat.L*.68f,pl.yl=(lat.h+lat.b)/2+104;else pl.xl=gauche ? d0-34 : g0+34,pl.yl=480;
                if (gps) { carte0=g0-24;carte1=d0+24;if (e.dispo!=PLEIN) (gauche ? carte1 : carte0)=720; }const float w=310*pl.s;pl.dy=std::clamp(max(sousCreux(e,pl.cx-w,pl.cx+w),sousCreux(e,pl.autre-w*.4f,pl.autre+w*.4f)-40*pl.s)+8-99+23*pl.s,0.f,90.f);pl.hg=g0;pl.hd=d0;
                if (e.page==OBD) { pl.cx=pl.autre=720;pl.s=1;pl.dy=std::clamp(sousCreux(e,420,1020)+f*.6f-32,0.f,60.f); }return; }
            }
            // Un seul grand compte-tours au milieu, le reste de part et d'autre.
            pl.R=min((e.grands ? 240.f : 200.f)*ampli(e,1.03f),largeX*.15f);pl.R=min(pl.R,(545-sousCreux(e,720-pl.R*.6f,720+pl.R*.6f)-14)/2);pl.y=545-pl.R;pl.x1=720;const float m=pl.R+22;float l=min(720-m-pl.g,pl.d-720-m);pl.s=std::clamp(l/640,.5f,1.f);l=min(l/2,340.f);
            const bool gauche=e.dispo==GAUCHE;pl.cx=gauche ? 720-m-l : 720+m+l;pl.autre=1440-pl.cx;pl.xl=gauche ? 720+m+12 : 720-m-12;pl.yl=490;if (gps && e.dispo!=PLEIN) (gauche ? carte1 : carte0)=720;const float w=310*pl.s;pl.dy=std::clamp(max(sousCreux(e,pl.cx-w,pl.cx+w),sousCreux(e,pl.autre-w*.4f,pl.autre+w*.4f)-40*pl.s)+8-99+23*pl.s,0.f,90.f);
            if (e.page==OBD) { pl.cx=pl.autre=720;pl.s=1;pl.dy=std::clamp(sousCreux(e,420,1020)+f*.6f-32,0.f,60.f); }   // tout l'afficheur est à lui
            bords(60+pl.dy,110+pl.dy,pl.hg,pl.hd);
    }
    bool tient=false;   // le compteur est assez large et assez haut pour deux cadrans de bord ; sinon il garde le rond
    bool lateral(const Etat& e) const { return (e.cadran==1 || e.cadran==3) && tient && !triple(e); }
    bool deux(const Etat& e) const { return e.cadran==2 && tient && !triple(e); }
    struct Lateral { float g=0,d=1440,h=40,b=636,L=250;static constexpr float Coin=96;
        std::vector<Gdiplus::PointF> trace;   // la ligne brisée des cadrans anguleux, à pas égaux ; vide : des coins ronds
        void angles() {
            const float H=b-h;std::vector<Gdiplus::PointF> p{{L,b},{L*.46f,b-H*.02f},{L*.10f,b-H*.24f},{0,b-H*.48f},{L*.14f,h+H*.22f},{L*.42f,h+H*.03f},{L,h}};
            for (int n=0;n<3;n++) { std::vector<Gdiplus::PointF> q{p[0]};for (size_t i=0;i+1<p.size();i++) { const auto a=p[i],c=p[i+1];const float k=n ? .25f : .16f;q.push_back({a.X+(c.X-a.X)*k,a.Y+(c.Y-a.Y)*k});q.push_back({c.X+(a.X-c.X)*k,c.Y+(a.Y-c.Y)*k}); }q.push_back(p.back());p=q; }
            std::vector<float> s{0};for (size_t i=1;i<p.size();i++) s.push_back(s.back()+std::hypot(p[i].X-p[i-1].X,p[i].Y-p[i-1].Y));size_t j=0;for (int i=0;i<=200;i++) { const float v=s.back()*i/200;while (j+2<s.size() && s[j+1]<v) j++;const float k=(v-s[j])/max(.001f,s[j+1]-s[j]);trace.push_back({p[j].X+(p[j+1].X-p[j].X)*k,p[j].Y+(p[j+1].Y-p[j].Y)*k}); }
        }
    } lat;   // les deux cadrans des bords : bord gauche, bord droit, haut, bas, largeur
    // Un point du bord, de 0 (en bas, vers le milieu) à 1 (en haut) ; dedans : de combien il rentre vers le milieu de l'écran.
    Gdiplus::PointF surBord(int cote,float t,float dedans) const {
        if (!lat.trace.empty()) {
            auto en=[&](float v) { v=std::clamp(v,0.f,1.f)*200;const int i=min(199,int(v));const auto a=lat.trace[i],b=lat.trace[i+1];return Gdiplus::PointF(a.X+(b.X-a.X)*(v-i),a.Y+(b.Y-a.Y)*(v-i)); };
            const auto p=en(t),a=en(t-.05f),b=en(t+.05f);const float dx=b.X-a.X,dy=b.Y-a.Y,m=max(.001f,std::hypot(dx,dy)),x=p.X-dy/m*dedans,y=p.Y+dx/m*dedans;return {cote ? lat.d-x : lat.g+x,y};
        }
        const float r=Lateral::Coin,a=lat.L-r,q=1.5707963f*r,h=max(1.f,lat.b-lat.h-2*r);float s=std::clamp(t,0.f,1.f)*(2*a+2*q+h),x,y,nx=1,ny=0;
        auto coin=[&](float cy,float v) { nx=-std::cos(v);ny=-std::sin(v);x=r-r*nx;y=cy-r*ny; };
        if (s<a) x=lat.L-s,y=lat.b,nx=0,ny=-1;else if ((s-=a)<q) coin(lat.b-r,1.5707963f+s/r);else if ((s-=q)<h) x=0,y=lat.b-r-s;else if ((s-=h)<q) coin(lat.h+r,3.1415927f+s/r);else x=r+s-q,y=lat.h,nx=0,ny=1;
        x+=nx*dedans;y+=ny*dedans;return {cote ? lat.d-x : lat.g+x,y};
    }
    std::vector<Gdiplus::PointF> longe(int cote,float a,float b,float dedans) const { const int n=max(1,int((b-a)*110+.5f));std::vector<Gdiplus::PointF> p;for (int i=0;i<=n;i++) p.push_back(surBord(cote,a+(b-a)*i/n,dedans));return p; }
    // Un cadran de bord. un : un chiffre toutes les `un` graduations ; il se remplit jusqu'à val, où brille l'aiguille.
    void rive(G& g,const Etat& e,int cote,float maxi,float pas,int un,float val,float rouge) {
        using namespace Gdiplus;const float R=max(lat.b-lat.h,lat.L)/2,x=cote ? lat.d-R : lat.g+R,y=(lat.h+lat.b)/2;auto trait=[&](G& h,C c,float l,float a,float b,float d,bool rond=false) { auto p=longe(cote,a,b,d);Pen s(c,l);s.SetLineJoin(LineJoinRound);if (rond) s.SetStartCap(LineCapRound),s.SetEndCap(LineCapRound);h.DrawLines(&s,p.data(),INT(p.size())); };
        const bool an=!lat.trace.empty();face(g,cote,x,y,R,maxi,rouge+lat.L,2+cote+2*an,lueur(),e.loupe,[&](G& h) {
            for (auto [l,a]:{std::pair<float,int>{34.f,16},{25.f,24},{17.f,38},{10.f,70}}) trait(h,col(lueur(),a),l,0,1,0,true);
            trait(h,C(255,27,30,36),15,0,1,11);if (rouge<maxi) trait(h,col(0x7A1019,255),15,rouge/maxi,1,11);trait(h,C(255,244,247,250),4,0,1,0,true);if (rouge<maxi) trait(h,col(Rouge),4,rouge/maxi,1,0);
            const int n=int(maxi/pas+.5f),fin=5;for (int i=0;i<=n*fin;i++) { const float t=float(i)/(n*fin);const bool gd=i%fin==0,ro=t*maxi>=rouge;const auto a=surBord(cote,t,20),b=surBord(cote,t,gd ? 38.f : 28.f);Pen s(ro ? col(Rouge) : gd ? C(255,244,246,249) : C(255,150,158,168),gd ? 3.6f : 1.7f);h.DrawLine(&s,a,b);
                if (gd && (i/fin)%un==0) { const auto q=surBord(cote,t,61);ecrire(h,std::to_wstring(int(t*maxi+.5f)),q.X,q.Y+1,(cote ? 24.f : 31.f)*ampli(e,1.2f),ro ? Rouge : 0xFFF4F6F9,1,true); } }
        });
        const float v=std::clamp(val/maxi,0.f,1.f);const uint32_t acc=e.accent;if (v>.004f && an) {
            // Anguleux : une nappe de la couleur du mode, qui s'éteint vers le milieu.
            for (int i=0;i<16;i++) { const float l=88-i*5.2f;trait(g,col(lueur(),6+i),l,0,v,l/2+3); }trait(g,col(melange(lueur(),0xFFFFFF,.35f),230),5,0,v,5);
        } else if (v>.004f) { for (auto [d,l,a]:{std::tuple<float,float,int>{33.f,28.f,16},{27.f,18.f,26},{21.f,10.f,44}}) trait(g,col(acc,a),l,max(0.f,v-.3f),v,d);
            // Sombre au départ, vif à l'aiguille.
            const int n=max(1,int(v*36));for (int i=0;i<n;i++) { const float k=(i+1.f)/n;trait(g,col(melange(0x14161A,acc&0xFFFFFF,.18f+.82f*k*k)),13,v*max(0.f,i-.15f)/n,v*k,11); } }
        const auto a=surBord(cote,v,-4),b=surBord(cote,v,46);const float dx=b.X-a.X,dy=b.Y-a.Y,m=std::hypot(dx,dy),nx=-dy/m,ny=dx/m;Pen halo(col(acc,80),15),noir(C(120,0,0,0),9);g.DrawLine(&halo,a,b);g.DrawLine(&noir,a,b);PointF p[]{{a.X+nx*4,a.Y+ny*4},{b.X+nx*1.6f,b.Y+ny*1.6f},{b.X-nx*1.6f,b.Y-ny*1.6f},{a.X-nx*4,a.Y-ny*4}};SolidBrush w(C(255,255,255,255));g.FillPolygon(&w,p,4);
    }
    void rives(G& g,const Etat& e) {
        // Dans un compteur bas, le bloc descend un peu : les flèches restent sous les chiffres du haut.
        const float u=e.mph ? .621371f : 1,m=(lat.b-lat.h)/2,fl=lat.h+100,y=max((lat.h+lat.b)/2,fl+108),xa=lat.g+lat.L*.68f,xb=lat.d-lat.L*.68f,xg=e.cadran==3 ? xb : xa,xd=e.cadran==3 ? xa : xb,z=ampli(e,1.12f),p=ampli(e,1.4f);const uint32_t cm[]{Vert,0xFFE8EDF2,Rouge};const wchar_t* nm[]{L"ECO",L"NORMAL",L"RACE"};
        rive(g,e,e.cadran==3,8,1,1,e.tours/1000,6.5f);rive(g,e,e.cadran!=3,e.mph ? 200.f : 320.f,e.mph ? 20.f : 20.f,2,e.vitesse*u,1e6f);
        clignotants(g,e,(xa+xb)/2,(xb-xa)/2,min(y-108,max(fl,y-150)),1.15f*ampli(e,1.2f));
        ecrire(g,e.rapport,xg,y-8,88*z,Blanc,1,true);ecrire(g,nm[e.mode],xg,y+56,22*p,cm[e.mode],1,true);ecrire(g,L"tr/min x 1000",xg,y-78,14*p,Gris);if (m>=225 && !(e.cadran==3 && e.grand && e.icoSub && e.basses.la)) icone(g,logo(e.marque),xg,y+118,56);
        ecrire(g,e.mph ? L"MPH" : L"KM/H",xd,y-78,18*p,Gris,1,true);ecrire(g,std::to_wstring(int(e.vitesse*u+.5f)),xd,y-8,84*z,Blanc,1,true);
    }
    // Ce qui ne change pas d'une image à l'autre (tour, graduations, chiffres) est peint une fois, puis reposé point pour point.
    struct Face { int style=-1;float R=0,maxi=0,rouge=0,u=0,loupe=1;uint32_t acc=0;std::unique_ptr<Gdiplus::Bitmap> b; };Face faces[2];static constexpr float Marge=44;
    template<class F> void face(G& g,int qui,float x,float y,float R,float maxi,float rouge,int style,uint32_t acc,float loupe,F peindre) {
        using namespace Gdiplus;auto& f=faces[qui];const float cote=2*(R+Marge);
        if (!f.b || f.style!=style || f.R!=R || f.maxi!=maxi || f.rouge!=rouge || f.u!=unite || f.loupe!=loupe || f.acc!=acc) {
            int t=max(8,int(std::ceil(cote*unite)));f.style=style;f.R=R;f.maxi=maxi;f.rouge=rouge;f.u=unite;f.loupe=loupe;f.acc=acc;f.b=std::make_unique<Bitmap>(t,t,PixelFormat32bppPARGB);G h(f.b.get());h.SetSmoothingMode(SmoothingModeAntiAlias);h.SetTextRenderingHint(TextRenderingHintAntiAlias);h.ScaleTransform(unite,unite);h.TranslateTransform(R+Marge-x,R+Marge-y);peindre(h);
        }
        PointF q(x-R-Marge,y-R-Marge);Matrix m;g.GetTransform(&m);m.TransformPoints(&q);auto z=g.Save();g.ResetTransform();g.SetInterpolationMode(InterpolationModeNearestNeighbor);g.DrawImage(f.b.get(),int(std::lround(q.X)),int(std::lround(q.Y)),INT(f.b->GetWidth()),INT(f.b->GetHeight()));g.Restore(z);
    }
    static void reflet(G& g,float x,float y,float R) { using namespace Gdiplus;float r=R+4;GraphicsPath v;v.AddEllipse(x-r*.88f,y-r*.97f,1.76f*r,1.02f*r);LinearGradientBrush b(PointF(x,y-r),PointF(x,y+r*.08f),C(26,255,255,255),C(0,255,255,255));g.FillPath(&b,&v); }
    // La lueur du mode de conduite le long d'un cadran : vert ECO, turquoise NORMAL, rouge RACE. trait(crayon) trace la ligne.
    template<class F> void briller(float k,F trait) const { using namespace Gdiplus;for (auto [l,a]:{std::pair<float,int>{34.f,16},{25.f,24},{17.f,38},{10.f,70},{5.5f,130}}) { Pen p(col(lueur(),a),l*k);p.SetLineJoin(LineJoinRound);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);trait(p); } }
    // Cadran rond. Seul au milieu, il dit tout. Dans une voiture à trois écrans, chaque rond a le sien : qui 0, le compte-tours ; 1, la vitesse. jauge : au bas de celui-là, de 0 à 1.
    void cadran(G& g,const Etat& e,int qui,float x,float y,float R,float maxi,float pas,float val,float rouge,int un,const std::wstring& gros,const std::wstring& petit,float jauge=0,bool alerte=false) {
        using namespace Gdiplus;constexpr float D=2.35619449f,T=4.71238898f;const bool t3=triple(e) || deux(e);const float k=R/150,ri=R*.58f;const uint32_t acc=e.accent;auto pt=[&](float a,float r) { return PointF(x+std::cos(a)*r,y+std::sin(a)*r); };
        face(g,qui,x,y,R,maxi,rouge,t3,acc,e.loupe,[&](G& h) {
            auto arc=[&](C c,float l,float r,float a,float s) { Pen p(c,l);h.DrawArc(&p,x-r,y-r,2*r,2*r,a,s); };
            creux(h,x,y,R+8,C(255,24,27,34),C(255,3,4,6));arc(C(38,255,255,255),10,R+6,120,300);arc(C(255,240,244,248),t3 ? 3.4f : 4.5f,R+6,120,300);
            if (rouge<maxi) { float a0=(D+T*rouge/maxi)*57.29578f,s=T*(1-rouge/maxi)*57.29578f,l=R*(t3 ? .28f : .38f);arc(col(0x9A101E,235),l,R-l/2,a0,s);arc(col(Rouge),4*k,R-2,a0,s); }
            Pen gb(col(0xFFF4F6F9),3*k),pb(col(0xFFA9B1BC),1.5f*k),gr(col(Rouge),3.5f*k),pr(col(Rouge),1.6f*k);const int n=int(maxi/pas+.5f),fin=5;const float tn=(un>1 ? 18.f : 27.f)*k;
            for (int i=0;i<=n*fin;i++) { float a=D+T*i/(n*fin),v=i*pas/fin;bool gd=i%fin==0,ro=v>=rouge;h.DrawLine(gd ? (ro ? &gr : &gb) : (ro ? &pr : &pb),pt(a,R),pt(a,R-(gd ? 14 : 7)*k));if (gd && (i/fin)%un==0) { auto q=pt(a,R-34*k);ecrire(h,std::to_wstring(int(v+.5f)),q.X,q.Y,tn,0xFFF4F6F9,1,true); } }
            rond(h,x,y+3,ri+3,C(150,0,0,0));creux(h,x,y,ri,C(255,22,25,32),C(255,5,6,9));arc(C(255,150,158,168),1.8f,ri,t3 ? 120.f : 0.f,t3 ? 300.f : 360.f);
            // Au bas du compte-tours : le liquide de refroidissement, bleu à froid et rouge à chaud, puis l'huile.
            if (t3 && !qui) { const float l=6*k,r=R-2*k;arc(C(255,52,56,63),l,r,94,28);arc(C(255,52,56,63),l,r,58,28);arc(col(Bleu),2.4f*k,r-l,115,7);arc(col(Rouge),2.4f*k,r-l,94,7);const float m=ampli(e,1.12f);ecrire(h,L"TEMPÉRATURE",x-R*.25f,y+R*.755f,8.8f*k*m,Gris);ecrire(h,L"MOTEUR",x-R*.22f,y+R*.825f,8.8f*k*m,Gris);ecrire(h,L"HUILE",x+R*.25f,y+R*.755f,8.8f*k*m,Gris); }
            else if (t3) { arc(C(255,52,56,63),6*k,R-2*k,58,64);ecrire(h,L"R",x-R*.40f,y+R*.80f,11*k,Rouge);ecrire(h,L"1/1",x+R*.40f,y+R*.80f,11*k,0xFFCFD5DC);ecrire(h,L"ESSENCE",x,y+R*.85f,11*k,Gris); }
            if (!qui) ecrire(h,L"tr/min x 1000",x,y+R*(t3 ? .43f : .72f),(t3 ? 9.5f : 12.f)*k*ampli(e,t3 ? 1.15f : 1.3f),Gris);   // à deux ronds il laisse le bas aux températures
        });
        { const float r=R+6;auto arc=[&](Pen& p) { g.DrawArc(&p,x-r,y-r,2*r,2*r,120.f,300.f); };briller(std::clamp(k,.7f,1.2f),arc);Pen b(C(255,244,247,250),t3 ? 2.6f : 4.f);arc(b); }
        const float a=D+std::clamp(val/maxi,0.f,1.f)*T,cx=std::cos(a),sy=std::sin(a);auto coin=[&](float r,float l) { return PointF(x+cx*r-sy*l,y+sy*r+cx*l); };const float r0=ri+3,r1=R-2,e0=3.4f*k,e1=1.5f*k;
        { Pen o(C(110,0,0,0),6*k),halo(col(acc,60),13*k);g.DrawLine(&halo,coin(r0,0),coin(r1,0));auto p=coin(r0,0),q=coin(r1,0);p.Y+=4;q.Y+=4;g.DrawLine(&o,p,q); }
        PointF ai[]{coin(r0,e0),coin(r1,e1),coin(r1,-e1),coin(r0,-e0)};SolidBrush va(col(acc)),cl(col(melange(acc&0xFFFFFF,0xFFFFFF,.55f)));g.FillPolygon(&va,ai,4);PointF co[]{coin(r0+2,1.1f*k),coin(r1-4,.5f),coin(r1-4,-.5f),coin(r0+2,-1.1f*k)};g.FillPolygon(&cl,co,4);
        const uint32_t cm[]{Vert,0xFFE8EDF2,Rouge};
        if (!t3) {
            // Réduit, le logo laisse sa place à la vitesse, qui grossit.
            const float t=(e.loupe-1)*2,s=ampli(e,1.38f),p=ampli(e,1.5f);if (t<.5f) icone(g,logo(e.marque),x,y-R*.36f,R*.26f*(1-2*t));
            ecrire(g,e.mph ? L"MPH" : L"KM/H",x,y-R*(.19f+.19f*t),R*.075f*p,Blanc);ecrire(g,std::to_wstring(int(e.vitesse*(e.mph ? .621371f : 1)+.5f)),x,y+R*(.02f-.10f*t),R*.36f*s,Blanc,1,true);ecrire(g,e.rapport,x,y+R*(.25f-.01f*t),R*.19f*ampli(e,1.25f),Blanc,1,true);ecrire(g,petit,x,y+R*(.41f+.01f*t),R*.08f*p,cm[e.mode],1,true);
        } else {
            ecrire(g,gros,x,y-R*(.03f+.04f*(e.loupe-1)*2),R*.38f*ampli(e,1.3f),Blanc,1,true);ecrire(g,petit,x,y+R*(.24f+.03f*(e.loupe-1)*2),R*.1f*ampli(e,1.35f),qui ? Gris : cm[e.mode],1,!qui);
            const float l=6*k,r=R-2*k;auto trait=[&](uint32_t c,float a,float s,float v) { Pen p(col(c),l);if (v>.01f) g.DrawArc(&p,x-r,y-r,2*r,2*r,a,-s*std::clamp(v,0.f,1.f)); };
            if (qui) trait(alerte ? Rouge : 0xFFF4F6F9,122,64,jauge),regulateur(g,e,x,y+R*.465f,R*.135f),ecrire(g,L"Autonomie "+longueur(e,e.portee),x,y+R*.70f,11.5f*k*ampli(e,1.25f),e.portee>=0 && e.portee<50 ? 0xFFFFB020 : 0xFFE3E8EE);else {
                trait(chaleur(e.eau),122,28,max(1/12.f,tiede(e.eau)));trait(alerte ? Rouge : 0xFFF4F6F9,86,28,jauge);const float m=ampli(e,1.2f),t=15*k*m,s=13.5f*k*m,Y=y+R*.65f;const uint32_t ch=alerte ? Rouge : Blanc;
                for (int i=0;i<2;i++) { const auto v=degres(i ? e.huile : e.eau);const uint32_t c=i ? ch : chaleur(e.eau);const float a=t*(i ? 1.25f : 1.1f),w=a+4*k+largeur(g,v,s),X=x+(i ? .25f : -.25f)*R-w/2;if (i) burette(g,X+t*.55f,Y,t,c);else thermometre(g,X+t*.55f,Y-t*.05f,t,c);ecrire(g,v,X+a+4*k,Y+1,s,c,0,true); }   // logo et degrés, centrés ensemble
            }
        }
        reflet(g,x,y,R);
    }
    static constexpr const wchar_t* Roues[]{L"Avant gauche",L"Avant droit",L"Arrière gauche",L"Arrière droit"};   // les pneus
    // Numéros du jeu, comptés par côté.
    static constexpr const wchar_t* Ouvrants[]{L"Avant gauche",L"Arrière gauche",L"Avant droite",L"Arrière droite",L"Capot",L"Coffre"};
    // La voiture vue de dessus : phares, portes et moteur montrent leur état.
    static void voiture(G& g,float x,float y,float h,const Etat& e) {
        using namespace Gdiplus;auto t=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(h/200,h/200);auto poly=[&](std::initializer_list<PointF> p,C c) { SolidBrush b(c);g.FillPolygon(&b,p.begin(),int(p.size())); };
        // Croisement : court et étalé, jaune. Route : long et droit, blanc bleuté.
        if (e.phares) { const bool r=e.phares>1;const float y=r ? -186.f : -138.f,d=r ? 50.f : 64.f;const C de=r ? C(215,214,232,255) : C(170,255,240,190),a=r ? C(0,190,215,255) : C(0,255,240,190);LinearGradientBrush b(PointF(0,-88),PointF(0,y),de,a);for (float s:{-1.f,1.f}) { PointF q[]{{s*36,-90},{s*d,y+2},{s*2,y+2},{s*18,-96}};g.FillPolygon(&b,q,4); } }
        { GraphicsPath p;p.AddEllipse(-66.f,-108.f,132.f,222.f);PathGradientBrush b(&p);b.SetCenterColor(C(220,0,0,0));C fin(0,0,0,0);int n=1;b.SetSurroundColors(&fin,&n);b.SetFocusScales(.5f,.7f);g.FillPath(&b,&p); }
        for (int i=0;i<4;i++) if (e.pneus>>i&1) { const float s=i&1 ? 1.f : -1.f,y=i<2 ? -58.f : 56.f;poly({{s*38,y-17},{s*51,y-17},{s*51,y+17},{s*38,y+17}},col(Rouge)); }
        for (float s:{-1.f,1.f}) { poly({{s*42,-32},{s*54,-26},{s*52,-18},{s*42,-22}},C(255,122,130,141));}
        // Chaque porte à sa place, charnière vers l'avant ; le capot et le coffre dépassent de la voiture.
        { Pen p(col(Rouge),6);for (int i=0;i<4;i++) if (e.porte>>i&1) { const float s=i<2 ? -1.f : 1.f,y=i&1 ? 14.f : -20.f;g.DrawLine(&p,s*43,y,s*76,y+26); }if (e.porte&16) poly({{-33,-88},{33,-88},{29,-116},{-29,-116}},col(Rouge));if (e.porte&32) poly({{-36,88},{36,88},{32,116},{-32,116}},col(Rouge)); }
        GraphicsPath c;c.AddBezier(-34.f,-92.f,-20.f,-103.f,20.f,-103.f,34.f,-92.f);c.AddBezier(34.f,-92.f,47.f,-70.f,42.f,-30.f,43.f,0.f);c.AddBezier(43.f,0.f,44.f,40.f,48.f,70.f,38.f,92.f);c.AddBezier(38.f,92.f,20.f,101.f,-20.f,101.f,-38.f,92.f);c.AddBezier(-38.f,92.f,-48.f,70.f,-44.f,40.f,-43.f,0.f);c.AddBezier(-43.f,0.f,-42.f,-30.f,-47.f,-70.f,-34.f,-92.f);c.CloseFigure();
        LinearGradientBrush b(PointF(-49,0),PointF(49,0),C(0,0,0,0),C(0,0,0,0));C k[]{col(0xFF4A515C),col(0xFFC9D0D8),col(0xFF9AA2AD),col(0xFFDDE2E8),col(0xFF565E69)};REAL q[]{0,.22f,.5f,.76f,1};b.SetInterpolationColors(k,q,5);g.FillPath(&b,&c);
        if (e.moteur) poly({{-33,-86},{33,-86},{36,-44},{-36,-44}},e.moteur>1 ? C(210,255,40,40) : C(190,255,150,20));
        const C v(255,14,18,25);poly({{-36,-36},{0,-42},{36,-36},{28,-12},{-28,-12}},v);poly({{-27,48},{27,48},{33,70},{0,75},{-33,70}},v);for (float s:{-1.f,1.f}) { poly({{s*39,-28},{s*31,-8},{s*30,44},{s*38,58}},v);poly({{s*34,-91},{s*40,-78},{s*28,-88}},e.feux&(s<0 ? 1 : 2) ? col(Rouge) : e.phares ? C(255,255,250,225) : C(255,225,232,240));poly({{s*37,91},{s*43,78},{s*24,93}},col(Rouge)); }
        Pen l(C(110,20,24,30),1.4f);g.DrawLine(&l,-20.f,-94.f,-27.f,-44.f);g.DrawLine(&l,20.f,-94.f,27.f,-44.f);g.DrawLine(&l,-42.f,6.f,-30.f,6.f);g.DrawLine(&l,42.f,6.f,30.f,6.f);g.Restore(t);
    }
    // Le couple, en Nm, qui donne ces chevaux à ce régime.
    static float couple(float ch,float tours) { return tours<800 ? 0 : ch*7023.5f/tours; }
    // Mode RACE : le banc de puissance. Puissance et couple du moment, puis les deux courbes mesurées à fond, chacune à son échelle comme sur une vraie fiche.
    void banc(G& g,const Etat& e) {
        using namespace Gdiplus;constexpr float X=570,L=300,Y=388,H=118,Tours=8000;constexpr uint32_t Jaune=0xFFFFC814;
        const float t=ampli(e,1.25f);ecrire(g,L"BANC DE PUISSANCE",720,150,22*ampli(e,1.15f),Blanc,1,true);plein(g,560,170,320,2,0xFF5C626B);
        std::vector<PointF> p,c;float mp=0,tp=0,mc=0,tc=0;for (size_t i=0;i<e.courbe.size();i++) if (const float v=float(e.courbe[i]);v>0) { const float t=(i+.5f)*250,k=couple(v,t);p.push_back({t,v});c.push_back({t,k});if (v>mp) mp=v,tp=t;if (k>mc) mc=k,tc=t; }
        auto valeur=[&](float x,const wchar_t* nom,float v,const wchar_t* u,uint32_t c) { ecrire(g,nom,x,194,16*t,Gris);ecrire(g,e.ch<0 ? L"--" : std::to_wstring(int(v/5+.5f)*5),x+8,224+3*(t-1)*4,36*ampli(e,1.1f),c,2,true);ecrire(g,u,x+14,229+3*(t-1)*4,17*t,Gris,0); };
        valeur(645,L"Puissance",e.ch,L"ch",Rouge);valeur(795,L"Couple",couple(e.ch,e.tours),L"Nm",Jaune);
        for (int i=0;i<=8;i+=2) { plein(g,X+L*i/8,Y-H,1,H,0xFF343A42);ecrire(g,std::to_wstring(i),X+L*i/8,Y+14,14*t,Gris); }plein(g,X,Y,L,1.5f,0xFF5C626B);
        { const float f=ampli(e,1.14f),y=Y+101;plein(g,575,y-21,290,1.5f,0xFF343A42);ecrire(g,L"Autonomie",577,y,16*f,Gris,0);ecrire(g,longueur(e,e.portee),863,y,23*f,e.portee>=0 && e.portee<50 ? 0xFFFFB020 : Blanc,2,true); }
        if (p.size()<3) { ecrire(g,L"Accélérez à fond",720,Y-H/2-12*t,18*t,Blanc);ecrire(g,L"pour mesurer la voiture",720,Y-H/2+12*t,16*t,Gris);return; }
        auto pose=[&](std::vector<PointF> v,float haut,uint32_t t,bool fond) {
            for (auto& q:v) q={X+L*q.X/Tours,Y-H*.9f*q.Y/haut};const int k=int(v.size());
            if (fond) { GraphicsPath a;a.AddCurve(v.data(),k,.3f);a.AddLine(v.back().X,Y,v.front().X,Y);a.CloseFigure();SolidBrush b(col(t,46));g.FillPath(&b,&a); }
            Pen s(col(t),3);s.SetLineJoin(LineJoinRound);g.DrawCurve(&s,v.data(),k,.3f);
        };
        pose(p,mp,Rouge,true);pose(c,mc,Jaune,false);
        // Où en est le moteur : un trait au régime du moment, un point par valeur.
        const float x=X+L*std::clamp(e.tours/Tours,0.f,1.f);plein(g,x-.75f,Y-H,1.5f,H,0xFFFFFFFF,120);
        if (e.ch>0) for (int i=0;i<2;i++) rond(g,x,Y-H*.9f*std::clamp(i ? e.ch/mp : couple(e.ch,e.tours)/mc,0.f,1.1f),5,col(i ? Rouge : Jaune),C(255,255,255,255),1.5f);
        auto maxi=[&](float x,float v,const wchar_t* u,float tr,uint32_t q) { ecrire(g,L"max "+std::to_wstring(int(v+.5f))+u,x,Y+42,17*t,q,1,true);ecrire(g,L"à "+milliers(int(tr/50+.5f)*50)+L" tr/min",x,Y+42+20*t,14*t,Gris); };
        maxi(645,mp,L" ch",tp,Rouge);maxi(795,mc,L" Nm",tc,Jaune);
    }
    // En ECO et NORMAL, le volet prend la place de la voiture et ce qu'il dit quitte le bas de l'écran. Une porte ouverte ramène la voiture.
    bool voletInfos(const Etat& e) const { return e.mode<2 && !e.porte && e.page!=OBD && !(e.page==GPS && e.dispo==PLEIN) && !triple(e) && !deux(e); }
    void informations(G& g,const Etat& e) {
        const float f=ampli(e,1.14f);if (!e.mode) feuille(g,720,196,2.3f,Vert);else ecrire(g,e.marque,720,204,min(36.f,36*290/max(1.f,largeur(g,e.marque,36))),Blanc,1,true);
        const std::wstring l[][2]{{L"Consommation",conso(e,e.conso)},{L"Autonomie",longueur(e,e.portee)},{L"Kilométrage",longueur(e,e.km)}};const float y[]{276,356,416};
        for (int i=0;i<3;i++) { plein(g,575,y[i]-30,290,1.5f,0xFF343A42);ecrire(g,l[i][0],577,y[i],16*f,Gris,0);ecrire(g,l[i][1],863,y[i],23*f,i==1 && e.portee>=0 && e.portee<50 ? 0xFFFFB020 : Blanc,2,true); }
        boite(g,575,298,290,7,3.5f,C(255,42,47,54));if (e.conso>0) boite(g,575,298,max(7.f,290*min(e.conso/20,1.f)),7,3.5f,col(0xFF000000|Contours[e.mode]));   // jauge du moment, pleine à 20 L/100 km
    }
    // Du côté où la page n'est pas : le banc de puissance en RACE, sinon le volet, ou la voiture vue de dessus, dont INFOS OBD donne le détail.
    void vehicule(G& g,const Etat& e) { if (e.mode==2) banc(g,e);else if (voletInfos(e)) informations(g,e);else voiture(g,720,342,290,e); }
    static std::wstring longueur(const Etat& e,float km) { return km<0 ? L"--" : milliers(int(km*(e.mph ? .621371f : 1)+.5f))+(e.mph ? L" mi" : L" km"); }
    static std::wstring conso(const Etat& e,float v) { return e.mph ? (v>0 ? std::to_wstring(int(235.215f/v+.5f)) : std::wstring(L"--"))+L" mpg" : (v>=0 ? nb(L"%.1f",min(v,99.9f)) : std::wstring(L"--"))+L" L/100 km"; }
    // Toutes les lignes d'INFOS OBD : 6 à gauche, 6 à droite. Le script connaît le rang de la première (◄► la change) et de Révisions (A).
    struct Info { std::wstring nom,valeur;uint32_t c; };
    static std::vector<Info> infos(const Etat& e) {
        constexpr uint32_t Orange=0xFFFFB020,Clair=0xFFE8EDF2;const wchar_t* ph[]{L"Éteints",L"Croisement",L"Route"};const uint32_t pc[]{Clair,Vert,Bleu};int np=0,no=0;const wchar_t* ou=L"";for (int i=0;i<4;i++) np+=e.pneus>>i&1;for (int i=0;i<6;i++) if (e.porte>>i&1) no++,ou=Ouvrants[i];
        return {{e.moyen ? L"Conso moyenne" : L"Conso instantanée",conso(e,e.moyen ? e.moyenne : e.conso),Clair},{L"Autonomie",longueur(e,e.portee),e.portee>=0 && e.portee<50 ? Orange : Clair},{L"Batterie",e.marche ? L"14,4 V" : L"12,3 V",Vert},
            {L"Moteur",e.moteur>1 ? L"Hors service" : e.moteur ? L"À réparer" : L"OK",e.moteur>1 ? Rouge : e.moteur ? Orange : Vert},{L"Phares",ph[e.phares],pc[e.phares]},{L"Feux",e.feux ? L"DÉFAUT" : L"OK",e.feux ? Rouge : Vert},
            {L"Révisions",e.revision<=0 ? L"À FAIRE" : L"dans "+longueur(e,e.revision),e.revision<=0 ? Orange : Vert},{L"Plaquettes",e.moteur>1 ? L"À changer" : L"OK",e.moteur>1 ? Rouge : Vert},{L"Lave-glace",L"Correct",Vert},
            {L"Pneus",!np ? std::wstring(L"OK") : np==1 ? L"1 HS" : std::to_wstring(np)+L" HS",np ? Rouge : Vert},{L"Portes",!no ? L"Fermées" : no==1 ? ou : std::to_wstring(no)+L" ouvertes",no ? Rouge : Vert},{L"Son portière",e.sonPorte ? L"OUI" : L"NON",Clair}};
    }
    // Tout l'afficheur : les lignes de part et d'autre de la voiture, chaque pneu avec sa pression. Trop étroit (trois écrans), c'est une liste.
    void obd(G& g,const Etat& e) {
        using namespace Gdiplus;const auto l=infos(e);
        if (triple(e)) { Etat f=e;f.rangs.clear();for (auto& i:l) f.rangs.push_back({i.nom,L"",&i==&l[0] || &i==&l[11] ? L"‹ "+i.valeur+L" ›" : i.valeur,0,i.c});liste(g,L"INFOS OBD",f,62,false);ecrire(g,e.sel==6 ? L"A révision faite" : e.sel==11 ? L"◄► alerte portière ouverte" : e.sel ? L"▲▼ ligne" : L"◄► moyenne / instantanée",720,508,15*ampli(e,1.4f),Gris);return; }
        const float W=min(min(720-pl.og,pl.od-720),760.f),k=std::clamp(W/690,.5f,1.1f),y0=(pl.dy+136-338)/k+338,f=ampli(e,1.22f);auto z=g.Save();g.TranslateTransform(720,338);g.ScaleTransform(k,k);g.TranslateTransform(-720,-338);
        const float bas=(636-338)/k+338,pas=min((bas-y0-34)/6,96.f),L=450;
        for (int c=0;c<2;c++) {
            const float x=c ? 720+690-L : 30.f;ecrire(g,c ? L"MAINTENANCE" : L"VÉHICULE",x+4,y0+14,19*f,Gris,0,true);if (c) cle(g,x+L-16,y0+13,1,Gris);
            for (int i=0;i<6;i++) { const int n=c*6+i;const float y=y0+34+i*pas,h=pas-8;const bool s=e.ouvert && e.sel==n;boite(g,x,y,L,h,10,s ? col(e.accent,60) : C(204,18,21,26),s ? col(e.accent) : C(255,38,43,50));ecrire(g,l[n].nom,x+18,y+h/2+1,21*f,Blanc,0,s);ecrire(g,!n || n==11 ? L"‹ "+l[n].valeur+L" ›" : l[n].valeur,x+L-16,y+h/2+1,21*f,l[n].c,2,true); }
        }
        // La vitesse reste lisible, même si le compteur est caché.
        const float ym=(y0+bas)/2+14,hv=min(340.f,bas-y0-150);ecrire(g,std::to_wstring(int(e.vitesse*(e.mph ? .621371f : 1)+.5f))+(e.mph ? L" mph" : L" km/h"),720,y0+20,30*f,Blanc,1,true);voiture(g,720,ym,hv,e);
        for (int i=0;i<4;i++) { const bool hs=e.pneus>>i&1;const float x=720+(i&1 ? 1.f : -1.f)*(hv*.27f+44),y=ym+(i<2 ? -.29f : .28f)*hv;ecrire(g,hs ? L"0,0" : i<2 ? L"2,4" : L"2,6",x,y-10*f,25*f,hs ? Rouge : Blanc,1,true);ecrire(g,hs ? L"HS" : L"bar OK",x,y+12*f,15*f,hs ? Rouge : Vert,1,true); }
        ecrire(g,longueur(e,e.km),720,bas-14,21*f,Gris,1,true);g.Restore(z);
    }
    // L'égaliseur de Subwoofer++ : ce que joue la radio derrière, un curseur par bande devant.
    void egaliseur(G& g,const Etat& e) {
        using namespace Gdiplus;const wchar_t* hz[]{L"20-60",L"60-250",L"250-500",L"500-2k",L"2-4k",L"4-6k",L"6-20k"};const bool t3=triple(e);const float f=ampli(e,1.3f),L=t3 ? 440.f : 600.f,x0=720-L/2,p=L/7,y0=216,y1=424,m=(y0+y1)/2;
        if (pl.dy<10) ecrire(g,L"ÉGALISEUR",720,156,22*ampli(e,1.2f),Blanc,1,true);boite(g,x0,180,L,300,12,C(204,12,14,18),C(255,38,43,50));
        const int n=int(e.spectre.size());for (int i=0;i<n;i++) { const float w=(L-20)/n,h=std::clamp(e.spectre[i],0.f,1.f)*(y1-y0);LinearGradientBrush b(PointF(0,y0-1),PointF(0,y1+1),col(Rouge,150),col(Bleu,110));g.FillRectangle(&b,x0+10+i*w,y1-h,max(1.f,w-2),h); }
        plein(g,x0+8,m,L-16,1.5f,0xFF5C626B);
        for (int i=0;i<7 && i<int(e.eq.size());i++) {
            const float x=x0+p*(i+.5f),v=std::clamp(e.eq[i],-12.f,12.f),y=m-v/12*(y1-y0)/2;const bool s=i==e.sel;if (s) boite(g,x-p/2+3,184,p-6,292,9,col(e.accent,52),col(e.accent));
            boite(g,x-3,y0,6,y1-y0,3,C(255,58,65,75));if (std::fabs(y-m)>1) plein(g,x-3,min(y,m),6,std::fabs(y-m),e.accent);boite(g,x-15,y-7,30,14,6,s ? C(255,255,255,255) : C(255,205,211,219),C(255,16,18,22),1.5f);
            wchar_t t[8];swprintf(t,8,L"%+d",int(std::lround(v)));ecrire(g,v ? t : L"0",x,200,18*f,s ? Blanc : 0xFFCFD5DC,1,true);ecrire(g,hz[i],x,454,(t3 ? 12.f : 15.f)*f,s ? Blanc : Gris,1,s);
        }
        ecrire(g,L"◄► bande     ▲▼ dB     ROND retour",720,508,15*ampli(e,1.4f),Gris);
    }
    static void feuille(G& g,float x,float y,float s,uint32_t c) {
        using namespace Gdiplus;auto t=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(s,s);GraphicsPath p;p.AddBezier(-10.f,9.f,-16.f,-8.f,2.f,-12.f,13.f,-12.f);p.AddBezier(13.f,-12.f,14.f,2.f,6.f,14.f,-10.f,9.f);p.CloseFigure();SolidBrush b(col(c));g.FillPath(&b,&p);Pen q(C(255,8,18,11),2);g.DrawBezier(&q,-14.f,14.f,-9.f,6.f,-3.f,0.f,6.f,-5.f);g.Restore(t);
    }
    static void bloc(G& g,float x,float y,float k,uint32_t c) {   // le moteur du voyant
        using namespace Gdiplus;auto z=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(k,k);Pen p(col(c),2.5f);PointF q[]{{-12,-4},{-7,-4},{-4,-8},{6,-8},{9,-3},{13,-3},{13,7},{8,7},{5,9},{-7,9},{-12,4}};g.DrawPolygon(&p,q,11);g.DrawLine(&p,-4.f,-12.f,6.f,-12.f);g.DrawLine(&p,-16.f,-4.f,-16.f,5.f);g.Restore(z);
    }
    static void cle(G& g,float x,float y,float k,uint32_t c) {   // la clé de la révision
        using namespace Gdiplus;auto z=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(k,k);g.RotateTransform(45);Pen p(col(c),2.5f);p.SetLineJoin(LineJoinRound);GraphicsPath q;q.AddArc(-8.f,-16.f,16.f,16.f,-50.f,125.f);q.AddLine(3.5f,14.f,-3.5f,14.f);q.AddArc(-8.f,-16.f,16.f,16.f,105.f,125.f);q.AddLine(-3.5f,-8.f,3.5f,-8.f);q.CloseFigure();g.DrawPath(&p,&q);g.Restore(z);
    }
    // Les flèches des clignotants, à ±dx du milieu ; k : leur taille.
    static void clignotants(G& g,const Etat& e,float x,float dx,float y,float k) {
        using namespace Gdiplus;for (int i=0;i<2;i++) { const float s=i ? 1.f : -1.f,X=x+s*dx;const bool on=e.clign>>i&1;PointF p[]{{X+s*20*k,y},{X,y-17*k},{X,y-7*k},{X-s*18*k,y-7*k},{X-s*18*k,y+7*k},{X,y+7*k},{X,y+17*k}};if (on) { Pen h(col(Vert,70),9*k);h.SetLineJoin(LineJoinRound);g.DrawPolygon(&h,p,7); }SolidBrush b(col(on ? Vert : 0xFF33373E));Pen c(C(200,0,0,0),1.5f);g.FillPolygon(&b,p,7);g.DrawPolygon(&c,p,7); }
    }
    void temoins(G& g,const Etat& e) {
        using namespace Gdiplus;constexpr uint32_t Eteint=0xFF40444B,Orange=0xFFFFB020;auto c=[&](bool o,uint32_t v) { return col(o ? v : Eteint); };
        // Croisement : vert, rayons vers le bas. Route : bleu, rayons droits, comme sur les vraies voitures.
        const bool rev=e.revision<=0;float x=720-(rev ? 2.5f : 2.f)*62,y=58;{ const bool r=e.phares>1;Pen p(c(e.phares>0,r ? Bleu : Vert),2.5f);g.DrawArc(&p,x-4,y-9,18.f,18.f,-90.f,180.f);g.DrawLine(&p,x+5,y-9,x+5,y+9);const float b=r ? 0.f : 1.5f;for (int i=-1;i<2;i++) g.DrawLine(&p,x-14,y+i*6+b,x-1,y+i*6-b); }
        x+=62;{ Pen p(c(e.frein,Rouge),2.5f);g.DrawEllipse(&p,x-9,y-9,18.f,18.f);g.DrawArc(&p,x-15,y-13,30.f,26.f,140.f,80.f);g.DrawArc(&p,x-15,y-13,30.f,26.f,-40.f,80.f);ecrire(g,L"P",x,y+1,14,e.frein ? Rouge : Eteint,1,true); }
        x+=62;bloc(g,x,y,1,e.moteur>1 ? Rouge : e.moteur ? Orange : Eteint);
        x+=62;{ bool b=e.essence<.12f;Pen p(c(b,Orange),2.5f);g.DrawRectangle(&p,x-9,y-10,12.f,20.f);g.DrawLine(&p,x-6,y-4,x,y-4);PointF q[]{{x+3,y+2},{x+7,y+2},{x+7,y+8},{x+11,y+8},{x+11,y-4},{x+6,y-9}};g.DrawLines(&p,q,6); }
        // Seules les portes ouvertes dépassent ; toutes fermées, le voyant éteint garde les deux de devant.
        x+=62;{ Pen p(c(e.porte>0,Rouge),2.5f);g.DrawRectangle(&p,x-7,y-10,14.f,20.f);const int o=e.porte ? e.porte : 5;for (int i=0;i<4;i++) if (o>>i&1) { const float s=i<2 ? -1.f : 1.f,h=i&1 ? y+3 : y-5;g.DrawLine(&p,x+s*7,h,x+s*15,h+6); }if (o&16) g.DrawLine(&p,x-5,y-14,x+5,y-14);if (o&32) g.DrawLine(&p,x-5,y+14,x+5,y+14); }
        if (rev) cle(g,x+62,y+1,1,Orange);   // seulement quand la révision est à faire
    }
    static std::wstring nb(const wchar_t* f,double v) { wchar_t t[48];swprintf(t,48,f,v);for (auto* p=t;*p;p++) if (*p==L'.') *p=L',';return t; }
    static std::wstring milliers(int v) { auto s=std::to_wstring(v);for (int i=int(s.size())-3;i>0;i-=3) s.insert(i,1,L'\x00A0');return s; }
    static std::wstring dist(float m) { return m<995 ? std::to_wstring(int(m/10+.5f)*10)+L" m" : nb(L"%.1f km",m/1000); }
    void liste(G& g,const std::wstring& titre,const Etat& e,float pas,bool photo) {
        using namespace Gdiplus;if (pl.dy<10) ecrire(g,titre,720,156,22*ampli(e,1.2f),Blanc,1,true);const int n=int(e.rangs.size()),Vus=vus(e);pas*=5.f/Vus;const float f=ampli(e,1.4f),L=triple(e) ? 440.f : 580.f,x0=720-L/2;const bool vieux=&e==&ancienE;const float d=vieux ? haut(e) : hautVu,sv=vieux ? float(e.sel) : selVu;
        const int i0=max(0,int(d)),i1=min(n,int(std::ceil(d))+Vus);auto z=g.Save();if (d!=std::floor(d)) g.SetClip(RectF(x0-6,177,L+12,Vus*pas-3),CombineModeIntersect);
        for (int i=i0;i<i1;i++) boite(g,x0,180+(i-d)*pas,L,pas-8,10,C(204,18,21,26),C(255,38,43,50));if (n) boite(g,x0,180+(sv-d)*pas,L,pas-8,10,col(e.accent,60),col(e.accent));
        for (int i=i0;i<i1;i++) {
            float y=180+(i-d)*pas,x=x0+(photo ? 78*ampli(e,1.12f) : 26.f),h=(pas-8)/2;bool s=i==e.sel;auto& r=e.rangs[i];
            const float dx=!vieux && i==valRang ? valSens*46*(1-valK) : 0;auto zv=g.Save();if (dx) g.SetClip(RectF(x0+L*.4f,y,L*.6f-6,pas-8),CombineModeIntersect);
            if (!photo && r.photo) position(g,e,int(r.photo)-1,x0+L/2+2+dx,y+h+4,true,.72f);   // l'icône de position, montrée à côté de son nom
            if (!r.droite.empty()) ecrire(g,r.droite,x0+L-16+dx,y+h,15*ampli(e,1.55f),r.teinte ? r.teinte : s ? Blanc : pale(e),2);
            g.Restore(zv);
            if (photo) { if (r.photo==LogoBt) logoBluetooth(g,x0+32*ampli(e,1.12f),y+h,42*ampli(e,1.25f));else portrait(g,r.photo,r.titre,x0+32*ampli(e,1.12f),y+h,42*ampli(e,1.25f)); }
            ecrire(g,r.titre,x,y+(r.note.empty() ? h : h-8*f),20*f,Blanc,0,s,min(300*f,x0+L-x-(r.droite.empty() ? 20.f : 120*f)));if (!r.note.empty()) ecrire(g,r.note,x,y+h+13*f,14*f,0xFF9AA2AC,0,false,min(330*f,x0+L-x-20));
        }
        g.Restore(z);if (n>Vus) { plein(g,x0+L+8-(L<500 ? 5 : 0),184,4,Vus*pas-16,0xFF262B32);plein(g,x0+L+8-(L<500 ? 5 : 0),184+(Vus*pas-16)*d/n,4,(Vus*pas-16)*Vus/n,e.accent); }
    }
    // Le portrait que le jeu donne à ses contacts, sinon l'initiale.
    // Le logo de Bluetooth++, tracé comme dans ce mod : signe blanc sur ovale bleu, dans une grille de 24 de haut. LogoBt : le numéro d'image qui le demande.
    static void logoBluetooth(G& g,float x,float y,float h) {
        using namespace Gdiplus;auto z=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(h/24,h/24);g.TranslateTransform(-12,-12);
        GraphicsPath o;o.AddBezier(12.f,0.f,17.24f,0.f,20.85f,2.49f,20.85f,12.f);o.AddBezier(20.85f,12.f,20.85f,21.51f,17.24f,24.f,12.f,24.f);o.AddBezier(12.f,24.f,6.76f,24.f,3.15f,21.51f,3.15f,12.f);o.AddBezier(3.15f,12.f,3.15f,2.49f,6.76f,0.f,12.f,0.f);o.CloseFigure();
        SolidBrush b(C(255,0,130,252));Pen r(C(255,255,255,255),1.55f);r.SetLineJoin(LineJoinMiter);g.FillPath(&b,&o);PointF t[]{{7.4f,7.4f},{16.4f,16.4f},{11.9f,20.6f},{11.9f,3.4f},{16.4f,7.6f},{7.4f,16.6f}};g.DrawLines(&r,t,6);g.Restore(z);
    }
    void portrait(G& g,uint32_t photo,const std::wstring& nom,float x,float y,float t) {
        using namespace Gdiplus;auto z=g.Save();GraphicsPath p;p.AddEllipse(x-t/2,y-t/2,t,t);g.SetClip(&p,CombineModeIntersect);bool ok=photo && icone(g,photo,x,y,t);g.Restore(z);
        if (!ok) { rond(g,x,y,t/2,C(255,43,49,58));if (nom.empty() && icone(g,Inconnu,x,y,t)) return;ecrire(g,nom.substr(0,1),x,y+1,t*.48f,Blanc,1,true); }
    }
    // La place des messages. haut : le plus grand, qui remonte un peu quand il grossit.
    void message(G& g,const Etat& e,bool haut=false) { const float k=pl.s*ampli(e,1.35f);g.TranslateTransform(pl.autre,338+pl.dy*.3f-(haut ? 114*(e.loupe-1) : 0));g.ScaleTransform(k,k);g.TranslateTransform(-720,-338); }
    // L'encadré d'appel : qui, sa photo, et ce qu'on peut faire. Du côté du compteur où la page n'est pas.
    void encadre(G& g,const Etat& e) {
        using namespace Gdiplus;auto& a=e.coup;const bool recu=a.etat==1;auto z=g.Save();message(g,e,recu);
        const float h=recu ? 296.f : 240.f,y=228;   // sous les cartes d'itinéraire
        boite(g,508,y-12,424,h+24,22,C(120,0,0,0),C(0,0,0,0),0);boite(g,516,y,408,h,16,C(246,9,11,14),col(Vert),2.4f);
        ecrire(g,recu ? L"APPEL ENTRANT" : a.etat==2 ? L"APPEL EN COURS" : L"EN COMMUNICATION",538,y+28,18,Vert,0,true);plein(g,538,y+48,364,1.5f,0xFF3A424C);
        ecrire(g,a.nom.empty() ? L"Numéro inconnu" : a.nom,538,y+88,29,Blanc,0,true,260);ecrire(g,a.statut,538,y+122,17,0xFFB4BBC4,0,false,260);
        rond(g,860,y+104,46,C(255,28,32,38),col(Vert),2.5f);portrait(g,a.photo,a.nom,860,y+104,86);
        auto ligne=[&](int i,float yy,uint32_t image,const wchar_t* t,const wchar_t* touche) { bool s=e.ouvert && i==a.sel;boite(g,532,yy,376,48,8,s ? col(Vert,46) : C(255,20,23,29),s ? col(Vert) : C(255,44,50,58),s ? 2.6f : 1.2f);portrait(g,image,L"",562,yy+24,30);ecrire(g,t,590,yy+25,21,Blanc,0,s);if (!e.ouvert && *touche) ecrire(g,touche,894,yy+25,15,Gris,2,true); };
        if (recu) { ligne(0,y+164,Decrocher,L"Prendre l'appel",L"HAUT");ligne(1,y+220,Raccrocher,L"Refuser l'appel",L""); } else ligne(0,y+164,Raccrocher,L"Raccrocher",L"");
        g.Restore(z);
    }
    // Les alertes (moteur, pneu, phare), au même endroit que l'encadré d'appel, jusqu'à ce que le joueur les ferme avec ROND.
    void probleme(G& g,const Etat& e) {
        using namespace Gdiplus;const int d=e.defaut;const uint32_t c=d==2 || d==3 ? Rouge : 0xFFFFB020;auto z=g.Save();message(g,e);
        int n=0,qui=0;for (int i=0;i<4;i++) if (e.pneus>>i&1) n++,qui=i;const std::wstring titre=d<3 ? L"PROBLÈME MOTEUR" : d==3 ? n>1 ? L"PNEUS CREVÉS" : L"PNEU CREVÉ" : e.feux==3 ? L"PHARES CASSÉS" : L"PHARE CASSÉ",
            quoi=d<3 ? d>1 ? L"Moteur hors service" : L"Moteur endommagé" : d==3 ? n>1 ? std::to_wstring(n)+L" pneus à plat" : Roues[qui] : e.feux==3 ? L"Gauche et droit" : e.feux==2 ? L"Avant droit" : L"Avant gauche",
            faire=d==2 ? L"Le véhicule ne peut plus rouler." : d==3 ? L"Ralentissez et changez le pneu." : L"Faites réparer le véhicule.";
        const float y=236;boite(g,508,y-12,424,240,22,C(120,0,0,0),C(0,0,0,0),0);boite(g,516,y,408,216,16,C(246,9,11,14),col(c),2.4f);
        if (d<3) bloc(g,574,y+56,2.1f,c);
        else if (d==3) { Pen p(col(c),5);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawArc(&p,548.f,y+30,52.f,50.f,-60.f,300.f);g.DrawLine(&p,556.f,y+84,592.f,y+84);ecrire(g,L"!",574,y+57,36,c,1,true); }
        else { Pen p(col(c),4.5f);g.DrawArc(&p,558.f,y+34,42.f,44.f,-90.f,180.f);g.DrawLine(&p,579.f,y+34,579.f,y+78);for (int i=-1;i<2;i++) g.DrawLine(&p,544.f,y+56+i*15,568.f,y+56+i*15);g.DrawLine(&p,548.f,y+86,600.f,y+26); }
        ecrire(g,titre,624,y+44,26,c,0,true,286);ecrire(g,quoi,624,y+76,19,Blanc,0,false,286);
        plein(g,538,y+106,364,1.5f,0xFF3A424C);ecrire(g,faire,720,y+130,18,0xFFB4BBC4,1,false,364);
        // Fermer : ROND, ou HAUT + ROND quand le cockpit est fermé.
        const float l=e.ouvert ? 0.f : 84.f,x=720-(l+34+76)/2;if (l) { boite(g,x,y+158,62,34,8,C(255,240,243,247),C(0,0,0,0),0);ecrire(g,L"HAUT",x+31,y+176,17,0xFF111418,1,true);ecrire(g,L"+",x+73,y+175,19,Blanc,1,true); }
        boite(g,x+l,y+158,34,34,8,C(255,240,243,247),C(0,0,0,0),0);Pen p(C(255,17,20,24),2.8f);g.DrawEllipse(&p,x+l+9,y+167,16.f,16.f);ecrire(g,L"Fermer",x+l+46,y+176,19,Blanc,0,true);g.Restore(z);
    }
    // Les kilomètres ou la révision à zéro : le décompte de 8 à 0 dans un anneau qui se vide, au même endroit que les autres messages.
    void remise(G& g,const Etat& e) {
        using namespace Gdiplus;const bool fait=e.raz<=0,tenu=!fait && e.raz<8;const uint32_t c=fait ? Vert : 0xFFFFB020;auto z=g.Save();message(g,e);
        const float y=236;boite(g,508,y-12,424,240,22,C(120,0,0,0),C(0,0,0,0),0);boite(g,516,y,408,216,16,C(246,9,11,14),col(c),2.4f);
        { Pen f(col(0xFF2B3038),7),p(col(c),7);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawEllipse(&f,546.f,y+50,92.f,92.f);const float a=fait ? 360.f : 360*e.raz/8;if (a>1) g.DrawArc(&p,546.f,y+50,92.f,92.f,-90.f,a); }
        ecrire(g,std::to_wstring(int(std::ceil(e.raz))),592,y+98,46,Blanc,1,true);
        ecrire(g,fait ? e.razRev ? L"RÉVISION FAITE" : L"KILOMÉTRAGE" : L"RÉINITIALISATION",664,y+58,23,c,0,true,246);ecrire(g,fait ? e.razRev ? L"Prochaine : "+longueur(e,PasRevision) : L"Remis à zéro" : tenu ? L"Gardez la touche appuyée" : e.razRev ? L"de la révision" : L"du kilométrage",664,y+90,18,Blanc,0,false,246);
        if (!fait) { boite(g,664,y+116,34,34,8,C(255,240,243,247),C(0,0,0,0),0);Pen p(C(255,17,20,24),2.8f);g.DrawRectangle(&p,673.f,y+125,16.f,16.f);ecrire(g,tenu ? L"Relâcher : annuler" : L"Maintenir 8 secondes",708,y+134,18,Blanc,0,true,204); }
        g.Restore(z);
    }
    void accueil(G& g,const Etat& e) {
        using namespace Gdiplus;auto z=g.Save();if (triple(e)) { g.TranslateTransform(720,CentreM);g.ScaleTransform(.62f,.62f);g.TranslateTransform(-720,-CentreM); }GraphicsPath h;h.AddEllipse(300.f,-120.f,840.f,840.f);PathGradientBrush b(&h);b.SetCenterColor(col(e.accent,85));C fin=col(e.accent,0);int n=1;b.SetSurroundColors(&fin,&n);g.FillPath(&b,&h);
        // Le logo grandit pendant que son anneau se trace, puis la marque monte en place, puis le modèle.
        auto part=[&](float de,float duree) { return doux(std::clamp((e.avance-de)/duree,0.f,1.f)); };const float l=.55f+.45f*part(0,.22f);auto voile=[](uint32_t c,float a) { return (c&0xFFFFFF)|uint32_t(a*255)<<24; };
        { auto y=g.Save();grossir(g,720,205,l);anneau(g,720,205,80,0xF2F5F8,0x353A42);creux(g,720,205,75,C(255,34,39,48),C(255,8,9,12));if (!icone(g,logo(e.marque),720,205,112)) ecrire(g,e.marque.substr(0,1),720,208,76,Blanc,1,true);g.Restore(y); }
        for (auto [w,a]:{std::pair<float,int>{11.f,70},{4.f,255}}) { Pen q(col(e.accent,a),w);q.SetStartCap(LineCapRound);q.SetEndCap(LineCapRound);g.DrawArc(&q,628.f,113.f,184.f,184.f,-90.f,max(1.f,360*part(0,.5f))); }   // le logo du jeu, sinon l'initiale
        std::wstring m;for (auto c:e.marque) { m+=c;m+=L'\x2009'; }const float va=part(.14f,.24f),vb=part(.32f,.24f);if (va>0) ecrire(g,m,720,345+18*(1-va),triple(e) ? min(72.f,72*700/largeur(g,m,72)) : 72.f,voile(Blanc,va),1,true);if (vb>0) ecrire(g,e.modele,720,424+12*(1-vb),26*ampli(e,1.4f),voile(0xC3C9D1,vb));plein(g,560,474,320,4,0xFF2B3038);plein(g,560,474,320*std::clamp(e.avance,0.f,1.f),4,e.accent);g.Restore(z);
    }
    static constexpr const wchar_t* noms[]{L"GPS",L"RADIO",L"CONTACTS",L"CONDUITE",L"INFOS OBD",L"AUDIO",L"AFFICHAGE"};
    void chiffres(G& g,const Etat& e,float x0,float x1,float x2) { const float s=22*ampli(e,1.36f);const bool sans=voletInfos(e);if (sans) x0=636,x1=804;wchar_t t[16];swprintf(t,16,L"%02d:%02d",e.heure,e.minute);ecrire(g,t,x0,547,s);ecrire(g,nb(L"%+.1f °C",e.temp),x1,547,s);if (!sans) ecrire(g,milliers(int(e.km*(e.mph ? .621371f : 1)))+(e.mph ? L" mi" : L" km"),x2,547,s); }
    // Régulateur actif : une pastille verte, le petit cadran avec sa flèche et la vitesse gardée. t : son rayon. À côté du panneau de limitation, ou dans le cadran de vitesse.
    void regulateur(G& g,const Etat& e,float x,float y,float t) {
        using namespace Gdiplus;if (e.regul<=0) return;auto z=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(t/30,t/30);rond(g,0,0,30,C(235,8,20,14),col(Vert),3);
        Pen p(col(Vert),2.8f);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawArc(&p,-11.f,-19.f,22.f,22.f,165.f,210.f);g.DrawLine(&p,0.f,-7.f,5.f,-13.f);SolidBrush b(col(Vert));PointF f[]{{9,-16},{18,-15},{12,-23}};g.FillPolygon(&b,f,3);
        ecrire(g,std::to_wstring(int(e.regul*(e.mph ? .621371f : 1)+.5f)),0,13,20,Blanc,1,true);g.Restore(z);
    }
    void limitation(G& g,const Etat& e) { if (e.limite<=0) return;auto z=g.Save();if (lateral(e) && !triple(e) && e.regul>0) g.TranslateTransform(-32*ampli(e,1.2f),0);grossir(g,pl.xl,pl.yl,ampli(e,1.2f));rond(g,pl.xl,pl.yl,26,C(255,255,255,255),C(255,216,21,42),7);ecrire(g,std::to_wstring(int(e.limite*(e.mph ? .621371f : 1)/5+.5f)*5),pl.xl,pl.yl+1,23,0xFF111111,1,true);g.Restore(z); }
    // L'écran central des voitures à trois écrans : témoins et onglet en haut, heure, température et kilomètres en bas.
    void centre(G& g,const Etat& e) {
        plein(g,-Large,-Large,CockpitL+2*Large,Large+122,0xFF08090B,242);plein(g,-Large,121,CockpitL+2*Large,1.5f,0xFF343A43);temoins(g,e);clignotants(g,e,720,205,58,.8f);
        if (e.ouvert) { ecrire(g,noms[e.page],720,92,20,Blanc,1,true);ecrire(g,L"‹",606,90,26,Gris);ecrire(g,L"›",834,90,26,Gris);constexpr float m=(NbOnglets-1)/2.f;for (int i=0;i<NbOnglets;i++) plein(g,720+(i-m)*22-8,110,16,3,0xFF3A414B);plein(g,720+(onglet-m)*22-8,110,16,3,e.accent); }
        else { icone(g,Musique,512,97,22);ecrire(g,e.media.empty() ? L"Aucun média" : e.media,732,97,18,e.media.empty() ? Gris : Blanc,1,false,390); }
        plein(g,-Large,528,CockpitL+2*Large,Large,0xFF08090B,242);chiffres(g,e,556,712,868);if (e.limite>0 && (e.page==GPS || e.page==CONDUITE)) limitation(g,e);
    }
    // Les deux ronds, chacun avec son cadran à sa taille. À l'accueil les aiguilles font un aller-retour, comme au démarrage d'une vraie voiture.
    void ronds(G& g,const Etat& e,float echelle) {
        const float H=CockpitL*std::clamp(e.ratio,.2f,.9f),avant=unite,u=e.mph ? .621371f : 1,mx=e.mph ? 200.f : 320.f,s=e.page==ACCUEIL ? std::sin(3.14159f*std::clamp(e.avance,0.f,1.f)) : -1;const wchar_t* nm[]{L"ECO",L"NORMAL",L"RACE"};auto z=g.Save();g.ResetTransform();g.ScaleTransform(echelle,echelle);unite=echelle;
        for (int i=0;i<2;i++) {
            const float x=e.trois[3*i]*CockpitL,y=e.trois[3*i+1]*H,r=e.trois[3*i+2]*CockpitL,R=r-42;rond(g,x,y,r,C(255,5,6,8));
            if (i) cadran(g,e,1,x,y,R,mx,20,s<0 ? e.vitesse*u : s*mx,9999,2,std::to_wstring(int(e.vitesse*u+.5f)),e.mph ? L"mph" : L"km/h",std::clamp(e.essence,0.f,1.f),e.essence<.12f);
            else cadran(g,e,0,x,y,R,8,1,s<0 ? e.tours/1000 : s*8,6.5f,1,e.rapport,nm[e.mode],std::clamp((e.huile-50)/80,0.f,1.f),e.huile>125);
        }
        unite=avant;g.Restore(z);
    }
    // Le fond du bas s'éteint avant les cadrans des côtés.
    void bandeau(G& g) const { using namespace Gdiplus;const float x=pl.hg-30,l=pl.hd-pl.hg+60;LinearGradientBrush b(PointF(x-1,0),PointF(x+l+1,0),C(0,0,0,0),C(0,0,0,0));const C z(0,8,9,11),p(242,8,9,11);C c[]{z,p,p,z};REAL q[]{0,70/l,1-70/l,1};b.SetInterpolationColors(c,q,4);g.FillRectangle(&b,x,528.f,l,132+Large); }
    // Entre deux grands ronds, la voiture prend la place de la carte dès qu'une porte est ouverte, comme sur une vraie.
    static bool montreVoiture(const Etat& e) { return e.page==GPS && e.porte && !e.ouvert; }
    void commun(G& g,const Etat& e) {
        using namespace Gdiplus;if (triple(e)) { centre(g,e);return; }
        // Là-haut le contour est souvent plus étroit : ce qui fait 2 w de large se rapproche du milieu, et rétrécit s'il touche le clignotant.
        const bool d2=deux(e);auto place=[&](float x,float w) { float s=pl.s;if (d2) s=e.page==OBD ? 1.f : min(s,(pl.hd-pl.hg)/(2*w));else if (e.page!=OBD) { const float pres=(pl.R+36)*.76f+30*ampli(e,1.3f),l=x<720 ? 720-pres-pl.hg : pl.hd-720-pres;s=std::clamp(l/(2*w),.4f,s);x=x<720 ? max(x,min(pl.hg+w*s,720-pres-w*s)) : min(x,max(pl.hd-w*s,720+pres+w*s)); }g.TranslateTransform(x,99+pl.dy);g.ScaleTransform(s,s);g.TranslateTransform(-720,-99); };
        // En haut : les onglets quand le cockpit est ouvert, sinon ce qui passe à la radio. Cinq onglets se voient à la fois : la bande défile avec celui qui est choisi.
        const float l=300*ampli(e,1.08f),w=255*ampli(e,1.18f);auto m=g.Save();place(pl.cx,l);PointF q[]{{720-l,76},{720+l,76},{720+w,122},{720-w,122}};SolidBrush b(C(238,8,9,11));g.FillPolygon(&b,q,4);
        if (e.ouvert) {
            const float p=98*ampli(e,1.24f),u=76*ampli(e,1.35f),c=std::clamp(onglet,2.f,NbOnglets-3.f),bord=p*2.5f;auto z=g.Save();g.SetClip(RectF(720-bord,76,2*bord,46),CombineModeIntersect);
            for (int i=0;i<NbOnglets;i++) if (std::fabs(i-c)<3) { const bool o=i==e.page;ecrire(g,noms[i],720+(i-c)*p,99,15*ampli(e,1.35f),o ? Blanc : pale(e),1,o); }
            plein(g,720+(onglet-c)*p-u/2,115,u,4,e.accent);g.Restore(z);const float v=(l+w)/2-9;if (c>2.01f) ecrire(g,L"‹",720-v,96,24,Blanc,1,true);if (c<NbOnglets-3.01f) ecrire(g,L"›",720+v,96,24,Blanc,1,true);
        } else { icone(g,Musique,496,99,22*ampli(e,1.3f));ecrire(g,e.media.empty() ? L"Aucun média" : e.media,730,99,17*ampli(e,1.5f),e.media.empty() ? Gris : Blanc,1,false,430); }
        g.Restore(m);m=g.Save();{ auto z=g.Save();place(pl.autre,(e.revision<=0 ? 176 : 145)*ampli(e,1.4f));if (e.page!=OBD && !d2) g.TranslateTransform(0,30);grossir(g,720,58,ampli(e,1.4f));temoins(g,e);g.Restore(z); }g.TranslateTransform(pl.autre,99+pl.dy);g.ScaleTransform(pl.s,pl.s);g.TranslateTransform(-720,-99);
        if (e.page==OBD) { clignotants(g,e,720,ampli(e,1.25f)*330,88,1.1f*ampli(e,1.3f));g.Restore(m);return; }   // INFOS OBD prend tout l'afficheur, compteur compris
        if (d2 ? montreVoiture(e) : !(e.page==GPS && e.dispo==PLEIN)) grossir(g,720,130,ampli(e,1.18f)),vehicule(g,e);g.Restore(m);
        const uint32_t cm[]{Vert,0xFFE8EDF2,Rouge};const wchar_t* nm[]{L"ECO",L"NORMAL",L"RACE"};
        if (d2) {
            bandeau(g);const float u=e.mph ? .621371f : 1,x2=1440-pl.x1;cadran(g,e,0,pl.x1,pl.y,pl.R,8,1,e.tours/1000,6.5f,1,e.rapport,nm[e.mode],std::clamp((e.huile-50)/80,0.f,1.f),e.huile>125);
            cadran(g,e,1,x2,pl.y,pl.R,e.mph ? 200.f : 320.f,20,e.vitesse*u,9999,2,std::to_wstring(int(e.vitesse*u+.5f)),e.mph ? L"mph" : L"km/h",std::clamp(e.essence,0.f,1.f),e.essence<.12f);
            clignotants(g,e,720,(pl.hd-pl.hg)/2-26,62+pl.dy,1.1f*ampli(e,1.3f));if (e.limite>0) limitation(g,e);chiffres(g,e,720-150*ampli(e,1.2f),720,720+150*ampli(e,1.2f));return;
        }
        if (lateral(e)) {
            bandeau(g);
            chiffres(g,e,560,720,884);rives(g,e);limitation(g,e);regulateur(g,e,pl.xl+(e.limite>0 ? 32*ampli(e,1.2f) : 0),pl.yl,29*ampli(e,1.2f));return;
        }
        cadran(g,e,0,pl.x1,pl.y,pl.R,8,1,e.tours/1000,6.5f,1,L"",nm[e.mode]);{ const float r=pl.R+36;clignotants(g,e,pl.x1,r*.76f,pl.y-r*.65f,ampli(e,1.3f)); }
        limitation(g,e);regulateur(g,e,2*pl.x1-pl.xl,pl.yl,32*ampli(e,1.2f));
        plein(g,-Large,528,CockpitL+2*Large,132+Large,0xFF08090B,242);chiffres(g,e,560,720,884);
        if (!e.mode) feuille(g,402,546,.85f,Vert);ecrire(g,nm[e.mode],e.mode ? 392.f : 420.f,547,19*ampli(e,1.36f),cm[e.mode],0,true);
    }
    static std::wstring degres(float t) { return std::to_wstring(int(std::lround(t)))+L" °C"; }
    // Les deux logos des voitures : le thermomètre dans l'eau, et la burette d'huile avec sa goutte. (x, y) : leur milieu ; t : leur hauteur.
    static void thermometre(G& g,float x,float y,float t,uint32_t c) {
        using namespace Gdiplus;auto m=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(t/24,t/24);Pen p(col(c),2.6f),f(col(c),2.f);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);f.SetStartCap(LineCapRound);f.SetEndCap(LineCapRound);SolidBrush b(col(c));
        g.DrawLine(&p,0.f,-10.f,0.f,3.f);g.FillEllipse(&b,-4.f,1.f,8.f,8.f);for (float v:{-9.f,-5.f,-1.f}) g.DrawLine(&f,2.f,v,6.5f,v);
        for (float s:{-1.f,1.f}) { PointF o[]{{s*6,5},{s*8,7},{s*10,3},{s*12.5f,5}};g.DrawBeziers(&f,o,4); }PointF o[]{{-12.5f,11},{-8,8.5f},{-6,13.5f},{0,11.5f},{6,9.5f},{8,13.5f},{12.5f,11}};g.DrawBeziers(&f,o,7);g.Restore(m);
    }
    static void burette(G& g,float x,float y,float t,uint32_t c) {
        using namespace Gdiplus;auto m=g.Save();g.TranslateTransform(x,y+t*.04f);g.ScaleTransform(t/24,t/24);Pen p(col(c),2.2f);p.SetLineJoin(LineJoinRound);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);SolidBrush b(col(c));
        PointF o[]{{-7,-2},{3,-2},{6,1},{13,-5},{14,-3.5f},{5,8},{-7,8}};g.FillPolygon(&b,o,7);g.DrawPolygon(&p,o,7);g.DrawLine(&p,-2.f,-3.f,-2.f,-7.f);g.DrawLine(&p,-5.f,-7.f,1.f,-7.f);PointF a[]{{-7,5},{-12,3},{-13,-3},{-7,-1}};g.DrawBeziers(&p,a,4);
        PointF q[]{{14,1},{16.6f,5},{16,8},{14,8},{12,8},{11.4f,5},{14,1}};g.FillClosedCurve(&b,q,6);g.Restore(m);
    }
    // Liquide de refroidissement et huile vont de 50 à 130°, en 12 traits. Le liquide a ses repères : bleu jusqu'à 70°, rouge à partir de 110°, et toujours un trait allumé.
    static float tiede(float t) { return std::clamp((t-50)/80,0.f,1.f); }
    static int segments(float t,bool liquide=false) { return max(liquide ? 1 : 0,int(tiede(t)*12+.5f)); }
    static uint32_t chaleur(float t) { return t<70 ? Bleu : t>=110 ? Rouge : 0xFFE8EDF2; }
    static constexpr uint32_t Blanche=0xFFEAF3FF;
    static uint32_t graduation(int i) { return i<3 ? Bleu : i<9 ? Blanche : Rouge; }
    // Une LED : éteinte, sa couleur se devine encore ; allumée, elle brille autour d'elle.
    static void led(G& g,float x,float y,float l,float h,uint32_t c,bool on) {
        if (!on) { boite(g,x,y,l,h,2.5f,col(melange(0xFF14171C,c,.24f)),col(melange(0xFF14171C,c,.34f)),1);return; }
        boite(g,x-3,y-3,l+6,h+6,5,col(c,46),C(0,0,0,0),0);boite(g,x-1.5f,y-1.5f,l+3,h+3,3.5f,col(c,80),C(0,0,0,0),0);boite(g,x,y,l,h,2.5f,col(c),C(0,0,0,0),0);plein(g,x+2.5f,y+1.5f,l-5,2,0xFFFFFFFF,150);
    }
    static uint32_t ledEau(const Etat& e,int i) { return e.eau>=110 ? Rouge : graduation(i); }
    static uint32_t ledHuile(const Etat& e,int i) { return e.huile>125 || i>10 ? Rouge : Blanche; }
    static uint32_t ledEssence(const Etat& e,int i) { return e.essence<.12f || !i ? Rouge : Blanche; }
    // Le bord gauche de l'écran à hauteur des jauges.
    float gaucheEnBas(const Etat& e) const {
        float g=720-largeX/2+30+lisere(e);const auto& b=e.bord;if (e.forme==6) for (float y:{570.f,600.f}) { const float v=(y+centreY)/hautY;float m=1e9f;for (size_t i=0;i<b.size();i++) { auto p=b[i],q=b[(i+1)%b.size()];if ((p.y<=v)!=(q.y<=v)) m=min(m,(p.x+(v-p.y)/(q.y-p.y)*(q.x-p.x)-.5f)*largeX+720); }if (m<1e8f) g=max(g,m+20+lisere(e)); }
        return g;
    }
    // Les températures en bas à gauche, l'essence et le nom des km à droite, la consommation au milieu.
    void bas(G& g,const Etat& e) {
        if (triple(e) || e.page==OBD) return;
        if (deux(e)) { if (pl.bas>632) { const float t=ampli(e,1.35f);ecrire(g,e.moyen ? L"CONSO MOYENNE" : L"CONSO INSTANTANÉE",720,583,14*t,Gris);ecrire(g,conso(e,e.moyen ? e.moyenne : e.conso),720,612,22*t,Blanc,1,true); }return; }
        // Dans l'afficheur agrandi il y a de la place vers les bords : LED d'un tiers plus larges.
        const bool gd=e.grand;float pas=gd ? 24*ampli(e,1.1f) : 18.f,lg=pas-4;const float ht=gd ? 15*ampli(e,1.2f) : 12.f,y1=gd ? 566.f : 570.f,y2=y1+22,tx=gd ? 17*ampli(e,1.4f) : 15*ampli(e,1.25f);constexpr uint32_t Clair=0xFFE3E8EE;
        auto jauge=[&](float x,float y,int v,auto couleur) { for (int i=0;i<12;i++) led(g,x+i*pas,y,lg,ht,couleur(e,i),i<v); };auto echelle=[&](float x,std::initializer_list<const wchar_t*> l) { int i=0;for (auto t:l) ecrire(g,t,x+lg/2+pas*5.5f*i++,620,tx,Clair,1,true); };
        // À gauche des LED : le logo, le nom et les degrés. Le nom est le plus long qui tienne ; s'il n'en tient aucun, les LED se resserrent et il rapetisse.
        const float ic=min(tx*1.2f,20.f),deg=largeur(g,L"130 °C",tx)+8;float tn=tx;auto prend=[&](const wchar_t* m) { return 12+deg+(*m ? largeur(g,m,tn)+10 : 0)+ic; };static constexpr const wchar_t* noms[]{L"TEMPÉRATURE MOTEUR",L"TEMP. MOTEUR",L"MOTEUR",L""};
        const float d=lateral(e) ? min(0.f,456-pas*12-min(pl.hg+prend(noms[0]),max(pl.hg+prend(noms[3]),644-pas*12))) : e.forme==6 && e.bord.size()>2 ? ecartJauges(e.bord,lisere(e)) : ecart*.55f,bord=lateral(e) ? pl.hg : max(gaucheEnBas(e),e.grand && e.icoSub && e.basses.la ? 720-largeX/2+146 : 0.f);int nm=0;auto choisir=[&]() { nm=0;while (nm<3 && prend(noms[nm])>456-pas*12-d-bord) nm++; };choisir();for (int i=0;i<7 && nm==3;i++) { tn=tx*.85f;pas-=1;lg=pas-4;choisir(); }
        const float x=456-pas*12-d,z=984+d;jauge(x,y1,segments(e.eau,true),ledEau);jauge(x,y2,segments(e.huile),ledHuile);echelle(x,{L"50",L"90",L"130"});
        const float xm=x-12-deg,xi=nm<3 ? xm-largeur(g,noms[nm],tn)-10-ic/2 : xm-ic/2;const uint32_t ch=e.huile>125 ? Rouge : Clair;
        for (int i=0;i<2;i++) { const float Y=(i ? y2 : y1)+ht/2+1;const uint32_t c=i ? ch : chaleur(e.eau);ecrire(g,degres(i ? e.huile : e.eau),x-12,Y,tx,c,2,true);if (nm<3) ecrire(g,i ? L"HUILE" : noms[nm],xm,Y,tn,Clair,2,true);if (i) burette(g,xi,Y,ic,c);else thermometre(g,xi,Y-1.5f,ic,c); }
        jauge(z,y2,int(std::clamp(e.essence,0.f,1.f)*12+.99f),ledEssence);echelle(z,{L"R",L"1/2",L"1/1"});ecrire(g,L"ESSENCE",z+pas*12+10,y2+ht/2+1,tx,Clair,0,true);
        if (voletInfos(e)) return;
        ecrire(g,L"Kilométrage",884,y1+ht/2-1,min(tx,17.f),Clair);   // sous les km de `chiffres` ; l'autonomie est dans le volet
        // La consommation choisie dans INFOS OBD, si le contour ne remonte pas à cet endroit.
        if (const float t=lateral(e) ? min(ampli(e,1.35f),(720-x-pas*12-8)/76) : ampli(e,1.35f);pl.bas>632 && t>.75f) {ecrire(g,e.moyen ? L"CONSO MOYENNE" : L"CONSO INSTANTANÉE",720,583,14*t,Gris);ecrire(g,conso(e,e.moyen ? e.moyenne : e.conso),720,612,22*t,Blanc,1,true); }
    }
public:
    Lieu normal(float x,float y) const { return {(x-720)/largeX+.5f,(y+centreY)/hautY}; }   // du dessin vers le contour, 0..1
    Dessin() {
        Gdiplus::GdiplusStartupInput i;Gdiplus::GdiplusStartup(&jeton,&i,nullptr);police=std::make_unique<Gdiplus::FontFamily>(L"Bahnschrift");if (!police->IsAvailable()) police=std::make_unique<Gdiplus::FontFamily>(L"Segoe UI");sans=std::make_unique<Gdiplus::FontFamily>(L"Arial");if (!sans->IsAvailable()) sans.reset(police->Clone());
    }
    ~Dessin() { dessins.clear();for (auto& f:faces) f.b.reset();etroite.reset();police.reset();sans.reset();repere.reset();Gdiplus::GdiplusShutdown(jeton); }
    const Monde* monde=nullptr;
private:
    // Passage d'un onglet à l'autre, comme sur les vrais : l'ancien panneau s'efface en glissant, le nouveau arrive de l'autre côté, le trait suit. Les cadrans ne bougent pas.
    static constexpr int Rien=-2;static constexpr double Duree=.36;
    float teinte[3]{};static constexpr uint32_t Contours[]{0x22E06A,0x19D3E6,0xFF2A38};   // lueur des cadrans : ECO vert, NORMAL bleu turquoise, RACE rouge
    int panneau=Rien,ancien=Rien,sens=0,page=-1,pageAvant=-1;double debut=-9,pageT=-9,vuT=0;float avance=1,avancePage=1,onglet=0,ongletDe=0,selVu=0,hautVu=0;bool bouge=false;
    Etat ancienE,dernier;Plan ancienPl,dernierPl;   // ce que montrait l'ancien panneau, et où
    // Un réglage ou un mode qui change : l'image d'avant s'efface dans la nouvelle (fondu), pendant que les cadrans et la carte prennent leur nouvelle taille (plan).
    static constexpr double Fondu=.35,Glisse=.45;double fonduT=-9,planT=-9,valT=-9,imageT=0;float fonduK=1,planK=1,valK=1;int valRang=-1,valSens=1;Vue avant,derniere;Plan planDe;float carteDe[2]{};
    static auto choix(const Etat& e) { return std::make_tuple(e.mode,e.style,e.dispo,e.grand,e.curseur,e.accent,e.relief,e.grands,e.mph,e.opacite,e.cadran); }
    static float doux(float x) { x=1-x;return 1-x*x*x; }
    static int vus(const Etat& e) { return e.loupe>1.25f ? 4 : 5; }   // les lignes d'une liste visibles à la fois
    static float haut(const Etat& e) { return float(std::clamp(e.sel-2,0,max(0,(e.page==OBD ? 12 : int(e.rangs.size()))-vus(e)))); }   // les 12 lignes d'INFOS OBD
    double maintenant() const { if (heure>=0) return heure;LARGE_INTEGER f,t;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return double(t.QuadPart)/f.QuadPart; }
    void animer(const Etat& e) {
        const bool neuf=page<0;const double t=maintenant();const int p=e.page==ACCUEIL ? Rien : e.page;
        if (p!=panneau) { ancien=panneau;panneau=p;sens=p<0 || ancien<0 ? 0 : (p-ancien+NbOnglets)%NbOnglets<=NbOnglets/2 ? 1 : -1;debut=p==Rien || ancien==Rien ? -9 : t;ancienE=dernier;ancienPl=dernierPl;selVu=float(e.sel);hautVu=haut(e); }
        if (e.page!=page) { const bool vif=page<0 || page==ACCUEIL || e.page==ACCUEIL;pageAvant=page;page=e.page;pageT=vif ? -9 : t;ongletDe=vif ? float(page) : onglet; }
        avance=std::clamp(float((t-debut)/Duree),0.f,1.f);avancePage=std::clamp(float((t-pageT)/Duree),0.f,1.f);const float k=doux(avancePage);onglet=ongletDe+(page-ongletDe)*k;
        const float f=1-std::exp(-std::clamp(float(t-vuT),0.f,1.f)*18),h=haut(e);vuT=t;auto suit=[&](float& v,float c) { v+=(c-v)*f;if (std::fabs(c-v)<.01f) v=c; };suit(selVu,float(e.sel));suit(hautVu,h);
        imageT=t;if (neuf) fonduT=planT=valT=-9;
        else if (page!=ACCUEIL) {
            const bool valeur=(e.page==AFFICHAGE || e.page==AUDIO) && dernier.page==e.page && !e.egal && e.sel==dernier.sel && e.rangs.size()==dernier.rangs.size() && e.sel<int(e.rangs.size()) && e.rangs[e.sel].droite!=dernier.rangs[e.sel].droite;
            if (valeur) valT=t,valRang=e.sel,valSens=e.sens<0 ? -1 : 1;
            if (valeur || dernier.page==ACCUEIL || choix(e)!=choix(dernier)) fonduT=t,avant=std::move(derniere);
            // Autre disposition ou autre style : le fondu seul, car en glissant les cadrans traverseraient la liste.
            if (e.dispo!=dernier.dispo || triple(e)) planT=-9;else if (e.grands!=dernier.grands) planT=t,planDe=dernierPl,carteDe[0]=carte0V,carteDe[1]=carte1V;
        }
        auto part=[&](double de,double duree) { return std::clamp(float((t-de)/duree),0.f,1.f); };fonduK=doux(part(fonduT,Fondu));valK=doux(part(valT,Fondu));planK=part(planT,Glisse);planK*=planK*(3-2*planK);
        bouge=avance<1 || avancePage<1 || selVu!=e.sel || hautVu!=h || fonduK<1 || planK<1 || valK<1;
        for (int i=0;i<3;i++) { const float c=float(Contours[std::clamp(e.mode,0,2)]>>(16-8*i)&255),q=neuf ? 1 : f*.45f;teinte[i]=std::fabs(c-teinte[i])<1.5f ? c : teinte[i]+(c-teinte[i])*q;bouge|=teinte[i]!=c; }
    }
    void glisser() {
        if (planK>=1) return;static_assert(sizeof(Plan)==16*sizeof(float));auto a=&planDe.R;auto b=&pl.R;for (int i=0;i<16;i++) b[i]=a[i]+(b[i]-a[i])*planK;
        carte0=carteDe[0]+(carte0-carteDe[0])*planK;carte1=carteDe[1]+(carte1-carteDe[1])*planK;
    }
    void fondre(Vue& v) {
        if (fonduK<1 && avant.l==v.l && avant.h==v.h && avant.rgba.size()==v.rgba.size()) {
            const int p=int(fonduK*256),q=256-p;auto a=avant.rgba.data();auto o=v.rgba.data();
            for (size_t i=0,n=v.rgba.size();i<n;i+=4) { const int x=a[i+3]*q,y=o[i+3]*p,z=x+y;if (z) for (int c=0;c<3;c++) o[i+c]=uint8_t((a[i+c]*x+o[i+c]*y)/z);o[i+3]=uint8_t(z>>8); }
        }
        derniere=v;
    }
    // Un panneau entier, posé avec sa transparence et décalé de dx.
    void couche(G& g,int l,int h,const Etat& e,int p,float a,float dx) {
        using namespace Gdiplus;if (a<=.01f) return;Bitmap b(l,h,PixelFormat32bppPARGB);Matrix m;g.GetTransform(&m);
        { G q(&b);q.SetSmoothingMode(SmoothingModeAntiAlias);q.SetTextRenderingHint(TextRenderingHintAntiAlias);q.SetTransform(&m);contenu(q,e,p); }
        ColorMatrix c{};for (int i=0;i<5;i++) c.m[i][i]=1;c.m[3][3]=min(a,1.f);ImageAttributes t;t.SetColorMatrix(&c);auto z=g.Save();g.ResetTransform();g.DrawImage(&b,Rect(int(std::lround(dx*unite)),0,l,h),0,0,l,h,UnitPixel,&t);g.Restore(z);
    }
    // Une flèche de direction : la tige, le coude, la pointe. t : sa hauteur. suite : la rue d'en face, comme sur la mini-carte.
    static void tourner(G& g,float x,float y,float t,int sens,C c,C suite=C(0,0,0,0)) {
        using namespace Gdiplus;auto m=g.Save();g.TranslateTransform(x,y);g.ScaleTransform((sens<0 ? -1 : 1)*t/50,t/50);Pen p(c,8),q(suite,7);p.SetLineJoin(LineJoinRound);p.SetStartCap(LineCapRound);SolidBrush b(c);
        if (sens) { if (suite.GetA()) g.DrawLine(&q,-10,-10,-28,-10);GraphicsPath l;l.AddLine(-10.f,21.f,-10.f,-1.f);l.AddArc(-10.f,-10.f,18.f,18.f,180.f,90.f);l.AddLine(0.f,-10.f,8.f,-10.f);g.DrawPath(&p,&l);PointF f[]{{6,-24},{24,-10},{6,4}};g.FillPolygon(&b,f,3); }
        else { g.DrawLine(&p,0,21,0,-6);PointF f[]{{-14,-5},{0,-24},{14,-5}};g.FillPolygon(&b,f,3); }
        g.Restore(m);
    }
    float largeur(G& g,const std::wstring& t,float s) { using namespace Gdiplus;Font f(police.get(),s,FontStyleBold,UnitPixel);RectF r;g.MeasureString(t.c_str(),-1,&f,PointF(0,0),StringFormat::GenericTypographic(),&r);return r.Width; }
    void cerne(G& g,const std::wstring& t,float x,float y,float s,int gras=0) {   // texte blanc cerné de noir, celui du jeu
        using namespace Gdiplus;GraphicsPath p(FillModeWinding);StringFormat o(StringFormat::GenericTypographic());p.AddString(t.c_str(),-1,police.get(),gras,s,PointF(x,y),&o);Pen q(C(255,16,17,20),s*.2f);q.SetLineJoin(LineJoinRound);SolidBrush b(C(255,255,255,255));g.DrawPath(&q,&p);g.FillPath(&b,&p);
    }
    // Le zoom de la carte, à sa droite : + en haut, - en bas, et entre les deux où l'on en est, de 0,5 à 2,5. Au bout, le signe s'éteint. Il ne se montre que pendant un zoom : `zoomVu`, de 0 à 1.
    void niveau(G& g,const Etat& e) {
        if (e.zoomVu<=0) return;auto v=[&](uint32_t c,int a=255) { return C(int(a*e.zoomVu),(c>>16)&255,(c>>8)&255,c&255); };
        const float x=triple(e) ? 900.f : 985.f,y=triple(e) ? 352.f : 330.f,H=62,t=std::clamp(std::log(e.zoom/.5f)/std::log(5.f),0.f,1.f);auto m=g.Save();grossir(g,x,y,ampli(e,1.2f));
        boite(g,x-17,y-H-32,34,2*H+64,17,v(0x0E1116,205),v(0x78828E,120),1.2f);const uint32_t p=t>.99f ? 0xFF565E69 : Blanc,q=t<.01f ? 0xFF565E69 : Blanc;
        plein(g,x-8,y-H-13.5f,16,3,p,int(255*e.zoomVu));plein(g,x-1.5f,y-H-20,3,16,p,int(255*e.zoomVu));plein(g,x-8,y+H+10.5f,16,3,q,int(255*e.zoomVu));
        boite(g,x-2,y-H+6,4,2*H-12,2,v(0x464E5A));const float n=y+(H-10)*(1-2*t);boite(g,x-2,n,4,y+H-6-n,2,v(e.accent));rond(g,x,n,6,v(0xFFFFFF));
        const uint32_t f=uint32_t(255*e.zoomVu)<<24|0xFFFFFF;ecrire(g,L"▲",x,y-H-44,14,f);ecrire(g,L"▼",x,y+H+45,14,f);g.Restore(m);
    }
    // Direction, distance et heure d'arrivée, chacun à la façon de son GPS : Google Maps, Waze, ou le jeu. De jour comme de nuit.
    void guidage(G& g,const Etat& e) {
        using namespace Gdiplus;const bool n=nuit(e),va=e.route.size()>1,jeu=e.style==ORIGINAL,waze=e.style==WAZE;const auto w=guide.suivre(e.route,{e.x,e.y});const float petit=1/pl.s-1,X0=triple(e) ? 496.f : 392.f;auto m=g.Save();std::swap(police,sans);
        // 50 km/h de moyenne. La durée est celle qu'on passe au volant ; l'heure est celle du jeu, où une minute dure 2 secondes.
        wchar_t t[40];const int mn=max(1,int(e.reste/13.9f/60+.5f)),h=(e.heure*60+e.minute+int(e.reste/13.9f/2))%1440;swprintf(t,40,mn<60 ? L"%d min" : L"%d h %02d",mn<60 ? mn : mn/60,mn%60);const std::wstring duree=t,km=dist(e.reste);swprintf(t,40,L"%02d:%02d",h/60,h%60);const std::wstring arrivee=t;
        const std::wstring rue=e.rue,vers=!w.sens ? rue.empty() ? L"Tout droit" : rue : !e.rueSuite.empty() ? e.rueSuite : w.sens<0 ? L"à gauche" : L"à droite",loin=dist(w.sens ? w.dist : e.reste);
        // En bas, la rue où l'on est ; panneau réduit, elle reste en bas et la direction en haut, pour ne pas couvrir la voiture.
        g.TranslateTransform(0,159*petit);
        const float z=ampli(e,1.32f),dz=(z-1)/.32f;auto large=g.Save();if (jeu) grossir(g,720,516,z);
        if (rue.empty()) {}   // route sans nom : pas de panneau
        else if (jeu) { boite(g,500,476,440,40,8,C(236,33,33,45),C(255,62,63,78),1.2f);ecrire(g,rue,720,497,20,Blanc,1,true,320);const wchar_t* pts[]{L"N",L"NO",L"O",L"SO",L"S",L"SE",L"E",L"NE"};ecrire(g,pts[int(std::floor(e.cap/45+.5f)+16)%8],524,497,16,Blanc,1,true); }
        else { const bool t3=triple(e);const float l=std::clamp(largeur(g,rue,18)+44,120.f,t3 && va ? 250.f : 300.f),x=!va ? 720.f : t3 ? 816.f : 736+97*dz;grossir(g,x,515,z);boite(g,x-l/2,479,l,36,18,waze ? (n ? C(245,40,52,84) : C(245,25,70,130)) : n ? C(245,32,90,190) : C(245,26,115,232),C(255,255,255,255),n ? 1.f : 2.f);ecrire(g,rue,x,498,18,Blanc,1,true,l-20); }
        g.Restore(large);large=g.Save();grossir(g,X0,515,z);
        if (va && !jeu) {
            const C fond=waze ? (n ? C(250,30,35,52) : C(252,255,255,255)) : n ? C(250,32,33,36) : C(252,255,255,255);const uint32_t gros=waze ? (n ? 0xFFFFFFFF : 0xFF1B2433) : n ? 0xFF81C995 : 0xFF188038,gris=n ? 0xFFBDC1C6 : 0xFF5F6368;
            boite(g,X0+2,434,180,84,waze ? 24.f : 16.f,C(50,0,0,0));cacher(g,X0,431,180,84,waze ? 24.f : 16.f);boite(g,X0,431,180,84,waze ? 24.f : 16.f,fond);ecrire(g,waze ? arrivee : duree,X0+90,460,32,gros,1,true);ecrire(g,waze ? duree+L" • "+km : km+L" • "+arrivee,X0+90,493,17,gris);
        }
        g.Restore(large);g.TranslateTransform(0,pl.dy/pl.s-345*petit*(pl.dy>20 ? .8f : 1));
        grossir(g,X0,137,z);
        if (va && jeu) {   // la même boîte que le jeu : l'ordre, la distance, et la flèche noire sur turquoise
            const float X=X0,Y=138,L=228,H=68;{ auto z=g.Save();GraphicsPath p;arrondi(p,X,Y,L+H,H,8);g.SetClip(&p,CombineModeIntersect);plein(g,X,Y,L+1,H,0xFF21212D);plein(g,X+L,Y,H,H,0xFF22E8CD);g.Restore(z); }
            ecrire(g,w.sens<0 ? L"Tournez à gauche" : w.sens>0 ? L"Tournez à droite" : L"Tout droit",X+16,Y+22,24,Blanc,0,true,L-20);ecrire(g,loin,X+16,Y+49,22,Blanc,0);tourner(g,X+L+H/2+(w.sens<0 ? -2.f : 2.f),Y+H/2+2,38,w.sens,C(255,16,20,24),C(70,0,40,60));
            cerne(g,km,X+4,Y+H+8,28);cerne(g,L"Arrivée "+arrivee,X+4,Y+H+42,17);
        } else if (va) {
            const C fond=waze ? (n ? C(250,24,28,44) : C(250,32,42,60)) : n ? C(250,11,83,69) : C(250,15,123,95),sous=waze ? (n ? C(250,44,50,74) : C(250,58,72,98)) : n ? C(250,7,60,50) : C(250,10,92,71);const float X=X0,Y=136,L=290,H=88,r=waze ? 20.f : 16.f;
            // « Puis » : le tournant d'après, quand il suit de près.
            const auto b=w.sens ? virage(e.route,w.s) : Virage{};if (b.sens && b.dist<250) { boite(g,X+10,Y+H-22,112,58,12,sous);ecrire(g,L"Puis",X+26,Y+H+18,18,Blanc,0);tourner(g,X+92,Y+H+17,24,b.sens,C(255,255,255,255)); }
            cacher(g,X,Y,L,H,r);boite(g,X,Y,L,H,r,fond);tourner(g,X+44,Y+H/2+1,54,w.sens,C(255,255,255,255));ecrire(g,loin,X+86,Y+29,34,Blanc,0,true);ecrire(g,vers,X+86,Y+65,20,waze ? 0xFFD5DCE8 : Blanc,0,!waze,L-96);
        }
        std::swap(police,sans);g.Restore(m);
    }
    void contenu(G& g,const Etat& e,int page) {
        using namespace Gdiplus;auto tout=g.Save();
        // Sous un contour qui descend, les onglets descendent aussi : la liste, de 178 à 514, reste dessous et rétrécit s'il le faut.
        const float sous=107+pl.dy+23*pl.s;const bool pousse=page!=GPS && page!=OBD && !triple(e) && pl.dy>=10 && 338-160*pl.s<sous;const float ks=pousse ? min(pl.s,(520-sous)/336) : pl.s;
        g.TranslateTransform(pl.cx,pousse ? sous : 338.f);g.ScaleTransform(ks,ks);g.TranslateTransform(-720,pousse ? -178.f : -338.f);auto aide=[&](const wchar_t* s) { ecrire(g,s,720,508,15*ampli(e,1.4f),Gris); };const float f=ampli(e,1.4f);
        if (page==GPS && !(deux(e) && montreVoiture(e))) {
            guidage(g,e);niveau(g,e);
        }
        if (page==RADIO) { liste(g,L"RADIO DU JEU",e,62,true);aide(L"▲▼ choisir     A écouter     CARRÉ éteindre     L1 / R1 onglets"); }
        if (page==CONTACTS) { if (e.rangs.empty()) { ecrire(g,L"CONTACTS DU TÉLÉPHONE",720,156,22*ampli(e,1.2f),Blanc,1,true);ecrire(g,L"Ouvre une fois Contacts dans le téléphone du jeu",720,310,19*f,Gris);ecrire(g,L"et fais défiler la liste : elle s'affichera ici.",720,310+28*f,19*f,Gris); } else { liste(g,L"CONTACTS DU TÉLÉPHONE",e,62,true);aide(L"▲▼ choisir     A appeler     L1 / R1 onglets"); } }
        if (page==AFFICHAGE) { liste(g,e.grand ? L"AFFICHAGE DU HUD" : L"AFFICHAGE DU COMPTEUR",e,62,false);aide(L"▲▼ ligne     ◄► changer"); }
        if (page==OBD) obd(g,e);
        if (page==AUDIO) { if (e.egal) egaliseur(g,e);else { if (e.rangs.empty()) { ecrire(g,L"AUDIO",720,156,22*ampli(e,1.2f),Blanc,1,true);ecrire(g,L"Réglages de Subwoofer++",720,300,20*f,Blanc,1,true);ecrire(g,e.media,720,300+30*f,17*f,Gris,1,false,triple(e) ? 440.f : 600.f); } else { liste(g,L"AUDIO",e,62,false);aide(L"▲▼ ligne     ◄► changer     A ouvrir l'égaliseur"); } } }
        if (triple(e) && page==CONDUITE) { const float k=.77f;g.TranslateTransform(720,330);g.ScaleTransform(k,k);g.TranslateTransform(-720,-330); }
        if (page==CONDUITE) {
            if (pl.dy<10) ecrire(g,L"MODE DE CONDUITE",720,156,22*ampli(e,1.2f),Blanc,1,true);struct { const wchar_t *n,*d;uint32_t c; } m[]{{L"ECO",L"Résistance forte",Vert},{L"NORMAL",L"Résistance moyenne",0xFFE8EDF2},{L"RACE",L"Gâchette libre",Rouge}};
            for (int i=0;i<3;i++) {
                float x=430+i*200.f,c=x+90;bool s=i==e.mode;boite(g,x,186,180,250,16,s ? col(m[i].c,38) : C(255,18,21,26),s ? col(m[i].c) : C(255,38,43,50),s ? 3.f : 1.5f);if (s) ecrire(g,L"ACTIF",c,416,14*f,m[i].c,1,true);if (!i) feuille(g,c,268,2.4f,Vert);else if (i==1) ecrire(g,L"N",c,270,54,m[i].c,1,true);
                else for (int a=0;a<4;a++) for (int d=0;d<3;d++) if ((a+d)%2==0) plein(g,c-26+a*13,248+d*13.f,13,13,Rouge);
                ecrire(g,m[i].n,c,342,28*ampli(e,1.25f),m[i].c,1,true);ecrire(g,m[i].d,c,388-4*(f-1)*2.5f,15*ampli(e,1.33f),0xFFC3C9D1);
            }
            if (e.ouvert) boite(g,430+std::clamp(&e==&ancienE ? float(e.sel) : selVu,0.f,2.f)*200,186,180,250,16,C(0,0,0,0),C(255,255,255,255),3);
            ecrire(g,e.ouvert ? L"◄► choisir     A confirmer     L1 / R1 onglets" : L"Clavier : Maj+1  Maj+2  Maj+3      Manette : tenir HAUT + R1",720,480,15*ampli(e,1.33f),Gris);
        }
        g.Restore(tout);
    }
public:
    double heure=-1;   // les essais donnent l'heure eux-mêmes
    void figer() { panneau=Rien;page=-1; }   // la prochaine image sort sans animation
    bool enMouvement() const { return bouge; }
    // La couleur de la lueur en ce moment : elle glisse d'un mode à l'autre.
    uint32_t lueur() const { return uint32_t(teinte[0])<<16|uint32_t(teinte[1])<<8|uint32_t(teinte[2]); }
    Vue cockpit(const Etat& e,const Plaque* carteJeu,float echelle) {
        const bool t3=triple(e);if (t3 && e.dispo!=CENTRE) { Etat f=e;f.dispo=CENTRE;return cockpit(f,carteJeu,echelle); }
        using namespace Gdiplus;const float H=CockpitL*std::clamp(e.ratio,.2f,.9f);Vue v;v.l=int(std::ceil(CockpitL*echelle));v.h=int(std::ceil(H*echelle));Bitmap im(v.l,v.h,PixelFormat32bppRGB);encadrer(e,v.l,v.h,H,echelle);
        voit=!e.grand || e.opacite<1;   // dans la voiture aussi : l'écran y est petit et penché
        {
            G g(&im);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAlias);g.ScaleTransform(echelle,echelle);
            // Le dessin garde ses proportions : il est centré dans le cadre, et rétréci là où la forme mange les coins.
            const float place[]{.93f,.97f,.93f,.88f,.8f,.99f,.96f};const float tient=e.fini ? .93f : place[e.forme];constexpr float milieu=338;float k=min(tient,H*tient/640);largeX=CockpitL/k;
            // Vrai compteur : cadrans à 28 % de la largeur de part et d'autre du milieu, comme ceux d'origine (mesuré sur l'Animus). Plus au bord, les mains les cachent.
            ecart=e.forme==6 ? max(0.f,largeX*.28f-484) : e.forme==5 ? (largeX-CockpitL)*.45f : 0;hautY=H/k;centreY=hautY/2-milieu;float mx=CockpitL/2,my=H/2,vu=milieu;
            if (t3) { auto& t=e.trois;k=(t[8]-t[6])*CockpitL/CentreL;mx=(t[6]+t[8])/2*CockpitL;my=(t[7]+t[9])/2*H;vu=CentreM;largeX=CockpitL/k;hautY=H/k;ecart=0;centreY=my/k-vu; }
            g.TranslateTransform(mx,my);g.ScaleTransform(k,k);g.TranslateTransform(-CockpitL/2,-vu);unite=k*echelle;origX=720-mx/k;origY=vu-my/k;
            placer(e,e.page==GPS);animer(e);glisser();const bool gps=e.page==GPS && !(deux(e) && montreVoiture(e)),passe=avancePage<1 && gps!=(pageAvant==GPS);const auto fin=pl;
            net.clear();if (!(gps || passe) || e.dispo!=PLEIN || planK<1) noircir(im,0,v.l,0);
            if (gps || passe) {
                placer(e,true);glisser();
                carte(g,im,e,carteJeu,pl.cx,carte0,carte1);
                // Les bords de la carte se fondent dans le noir.
                g.Flush(FlushIntentionSync);auto col=[&](float x) { return int(std::lround((x-origX)*unite)); };const int l=int(80*unite);
                if (carte0>origX) noircir(im,0,col(carte0)+l,-l);if (carte1<origX+largeX) noircir(im,col(carte1)-l,v.l,l);if (passe) noircir(im,0,v.l,0,gps ? 1-doux(avancePage) : doux(avancePage));pl=fin;
            }
            carte0V=carte0;carte1V=carte1;g.Flush(FlushIntentionSync);noterFond(im,e);if (e.grand && e.page!=ACCUEIL) couvrir(v.l,v.h);
            if (e.page==ACCUEIL) accueil(g,e);
            else {
                commun(g,e);
                if (avance<1) {
                    std::swap(pl,ancienPl);couche(g,v.l,v.h,ancienE,ancien,1-avance*2.4f,-sens*70*doux(avance));std::swap(pl,ancienPl);
                    const float k=doux(std::clamp((avance-.2f)/.8f,0.f,1.f));couche(g,v.l,v.h,e,panneau,k,sens*90*(1-k));
                } else contenu(g,e,panneau);
            }
            if (e.page!=ACCUEIL) { bas(g,e);if (e.grand && e.icoSub && e.basses.la) caisson(g,e);if (e.coup.etat) encadre(g,e);else if (e.raz>=0) remise(g,e);else if (e.defaut) probleme(g,e); }
            if (t3) ronds(g,e,echelle);
        }
        dernier=e;dernierPl=pl;poser(im,v);fondre(v);for (double* q:{&fonduT,&planT,&valT}) if (*q==imageT) *q=maintenant();return v;   // la première image d'un style prend 50 ms : l'animation part après elle
    }
    // Le logo du mod, de la même famille que celui de Subwoofer++ : un compteur cerclé de jaune (choix de Jeff), l'aiguille jaune et le « ++ ». r : son rayon ; a : son opacité ; tour : où en est l'aiguille, de 0 à 1.
    static constexpr uint32_t Or=0xFFFFC814;
    static void embleme(G& g,float x,float y,float r,float a=1,float tour=1) {
        using namespace Gdiplus;auto t=[&](uint32_t c,float k=1) { return col(c,int(255*a*k)); };auto m=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(r/100,r/100);
        { LinearGradientBrush f(PointF(0,-100),PointF(0,100),t(0xFF2B2E34),t(0xFF0B0C0E));g.FillEllipse(&f,-96.f,-96.f,192.f,192.f); }
        { Pen p(t(Or),17);g.DrawEllipse(&p,-90.f,-90.f,180.f,180.f); }
        for (int i=0;i<7;i++) { const float q=(150+i*40)*.0174533f,c=std::cos(q),s=std::sin(q);Pen p(t(i>4 ? Or : Blanc),9);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawLine(&p,58*c,58*s,68*c,68*s); }
        { const float q=(150+240*.72f*tour)*.0174533f,c=std::cos(q),s=std::sin(q);PointF n[]{{-s*9,c*9},{c*52,s*52},{s*9,-c*9}};SolidBrush b(t(Or));g.FillPolygon(&b,n,3);SolidBrush w(t(Blanc));g.FillEllipse(&w,-12.f,-12.f,24.f,24.f); }
        for (float u:{-19.f,19.f}) { SolidBrush b(t(Blanc));g.FillRectangle(&b,u-15,43.f,30.f,10.f);g.FillRectangle(&b,u-5,33.f,10.f,30.f); }
        g.Restore(m);
    }
    // La ligne « MODE RACE (R1) », dans le style des invites du jeu, tant que HAUT est tenu en vue extérieure. Elle glisse en arrivant ; quand le mode change, l'ancien nom s'en va vers le haut,
    // le nouveau monte à sa place et la touche s'enfonce. Vide une fois disparue. Unités : 1080 de haut, touche centrée en (410, 40), trait à 73.
    // La ligne au-dessus, à 66 : le logo, le nom du mod et TRIANGLE, qui ouvre l'afficheur. ouvre : faux moteur coupé, la touche est alors éteinte.
    static constexpr float InviteL=440,InviteLigne=66,InviteH=84+InviteLigne;
    Vue invite(bool tenue,int mode,float echelle,bool ouvre=true) {
        using namespace Gdiplus;const double t=maintenant();const float pas=std::clamp(float(t-invT),0.f,.05f);invT=t;
        if (mode!=invMode) { invAvant=invVu>0 ? invMode : mode;invA=invVu>0 ? t : -9;invMode=mode; }
        invVu=std::clamp(invVu+(tenue ? pas/.24f : -pas/.16f),0.f,1.f);if (invVu<=0) return {};if (tenue) invOuvre=ouvre;
        const float k=doux(invVu),r=std::clamp(float((t-invA)/.34),0.f,1.f),d=doux(r);const wchar_t* noms[]{L"ECO",L"NORMAL",L"RACE"};const uint32_t teintes[]{Vert,Blanc,Rouge};
        if (!etroite) { etroite=std::make_unique<FontFamily>(L"Bahnschrift SemiBold Condensed");if (!etroite->IsAvailable()) etroite=std::make_unique<FontFamily>(L"Bahnschrift");if (!etroite->IsAvailable()) etroite.reset(police->Clone()); }
        Vue v;v.l=int(std::ceil(InviteL*echelle));v.h=int(std::ceil(InviteH*echelle));Bitmap im(v.l,v.h,PixelFormat32bppARGB);
        {
            G g(&im);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform(echelle,echelle);g.TranslateTransform((1-k)*46,InviteLigne);StringFormat o(StringFormat::GenericTypographic());o.SetFormatFlags(o.GetFormatFlags()|StringFormatFlagsNoWrap);
            // Un mot en capitales de 18 de haut, bordé de sombre comme ceux du jeu ; x : son bord droit. Rend sa largeur.
            auto mot=[&](const wchar_t* m,float x,float y,uint32_t c,float a) { GraphicsPath p(FillModeWinding);p.AddString(m,-1,etroite.get(),FontStyleRegular,25.4f,PointF(0,0),&o);RectF b;p.GetBounds(&b);if (a>.01f) { Matrix z;z.Translate(x-b.X-b.Width,y-b.Y-b.Height/2);p.Transform(&z);Pen q(C(BYTE(150*a*k),0,0,0),3.4f);q.SetLineJoin(LineJoinRound);SolidBrush s(col(c,int(255*a*k)));Pen gras(col(c,int(255*a*k)),.8f);g.DrawPath(&q,&p);g.FillPath(&s,&p);if (a*k>=1) g.DrawPath(&gras,&p); }return b.Width; };
            const float l0=mot(noms[invAvant],0,0,0,0),l1=mot(noms[mode],0,0,0,0);
            if (r<1) mot(noms[invAvant],384,40-24*d,teintes[invAvant],1-min(1.f,r*1.6f));mot(noms[mode],384,40+24*(1-d),teintes[mode],d);mot(L"MODE",384-(l0+(l1-l0)*doux(l1>l0 ? min(1.f,r*2) : max(0.f,r*1.7f-.7f)))-11,40,Blanc,1);   // il ne touche jamais le mot qui part
            { LinearGradientBrush b(PointF(255,0),PointF(433,0),C(0,255,255,255),C(BYTE(165*k),255,255,255));g.FillRectangle(&b,256.f,72.f,176.f,2.f); }
            {
                const float w=mot(L"++",384,39-InviteLigne,Or,1),n=mot(L"VirtualCockpit",381-w,40-InviteLigne,Blanc,1);rond(g,381-w-n-27,40-InviteLigne,20.2f,C(BYTE(110*k),0,0,0));embleme(g,381-w-n-27,40-InviteLigne,19,k,k);
                { LinearGradientBrush b(PointF(181,0),PointF(433,0),C(0,255,255,255),C(BYTE(165*k),255,255,255));g.FillRectangle(&b,182.f,72-InviteLigne,250.f,2.f); }
                boite(g,393,27-InviteLigne,34,26,7,C(BYTE((invOuvre ? 255 : 90)*k),255,255,255));Pen p(C(BYTE(255*k),14,16,19),2.4f);p.SetLineJoin(LineJoinRound);const float y=40-InviteLigne;PointF t3[]{{410,y-8},{418.5f,y+6.5f},{401.5f,y+6.5f}};g.DrawPolygon(&p,t3,3);
            }
            // La touche : un anneau de la couleur du mode s'en échappe à l'appui ; sinon elle respire, pour dire qu'elle attend.
            const float souffle=.5f+.5f*float(std::sin(t*4.2)),enfonce=r<1 ? std::sin(3.14159f*r) : 0,e=1-.16f*enfonce;auto z=g.Save();g.TranslateTransform(410,40);g.ScaleTransform(e,e);
            if (r<1) { const float q=6+15*d;boite(g,-17-q*.5f,-13-q*.5f,34+q,26+q,8+q*.4f,C(0,0,0,0),col(teintes[mode],int(230*(1-r)*k)),2.6f); }
            else boite(g,-20,-16,40,32,9,C(0,0,0,0),col(teintes[mode],int((40+120*souffle)*k)),2);
            boite(g,-17,-13,34,26,7,C(BYTE(255*k),255,255,255));{ GraphicsPath p(FillModeWinding);p.AddString(L"R1",-1,etroite.get(),FontStyleRegular,21,PointF(0,0),&o);RectF b;p.GetBounds(&b);Matrix m;m.Translate(-b.X-b.Width/2,-b.Y-b.Height/2);p.Transform(&m);SolidBrush s(C(BYTE(255*k),14,16,19));g.FillPath(&s,&p); }
            g.Restore(z);
        }
        copier(im,v);return v;
    }
    // Le volet des sous-titres : il sort du bord gauche de l'afficheur agrandi, les répliques y montent en liste. Unités : 1080 de haut ; l, h : le volet seul, VoletM : la marge autour.
    // Rend faux s'il n'y a rien de neuf à montrer. total : combien de répliques depuis le début, une de plus fait monter la liste.
    static constexpr float VoletM=26;
    bool volet(Vue& v,bool ouvert,const std::vector<Replique>& r,uint64_t total,float l,float h,float echelle,float opacite) {
        using namespace Gdiplus;const double t=maintenant();const float pas=std::clamp(float(t-volT),0.f,.05f);volT=t;if (total!=volNo) volNo=total,volA=t;
        volVu=std::clamp(volVu+(ouvert ? pas/.32f : -pas/.26f),0.f,1.f);if (volVu<=0) { const bool restait=!v.rgba.empty();v={};volCle={};return restait; }
        const float k=doux(volVu),arrive=doux(std::clamp(float((t-volA)/.32),0.f,1.f));const int W=int(std::ceil((l+VoletM)*echelle)),H=int(std::ceil((h+2*VoletM)*echelle));
        const auto fond=std::make_tuple(l,h,opacite,lueur());const auto cle=std::make_tuple(W,H,total,k,arrive,fond);if (cle==volCle) return false;volCle=cle;
        // Le fond et son contour : préparés une fois, en unités, puis étirés ; ils sont flous de toute façon. Pas de bord droit : c'est celui de l'afficheur.
        const int fl=int(l+VoletM),fh=int(h+2*VoletM);
        if (fond!=volFondCle || volFond.empty()) {
            volFondCle=fond;volPlein.clear();volFond.resize(size_t(fl)*fh*4);auto o=volFond.data();const float R=24,cy=VoletM+h/2;
            for (int y=0;y<fh;y++) for (int x=0;x<fl;x++,o+=4) {
                const float X=VoletM-(x+.5f)+R,Y=std::fabs(y+.5f-cy)-h/2+R,d=std::hypot(max(X,0.f),max(Y,0.f))+min(max(X,Y),0.f)-R;
                const float n=std::clamp(.5f-d,0.f,1.f)*opacite*.92f,a=.35f*(d<0 ? std::exp(d/1.2f) : max(0.f,1-d)),s=a+n*(1-a);   // le même filet gris que l'afficheur
                for (int i=0;i<3;i++) o[i]=uint8_t(s>0 ? (56*a+10*n*(1-a))/s : 0);o[3]=uint8_t(s*255+.5f);
            }
        }
        if (volPlein.empty() || volTaille!=std::make_pair(W,H)) {
            volTaille={W,H};volPlein.assign(size_t(W)*H,0);Bitmap p(W,H,W*4,PixelFormat32bppARGB,(BYTE*)volPlein.data()),b(fl,fh,fl*4,PixelFormat32bppARGB,volFond.data());G g(&p);ImageAttributes q;q.SetWrapMode(WrapModeTileFlipXY);
            g.SetCompositingMode(CompositingModeSourceCopy);g.SetInterpolationMode(InterpolationModeBilinear);g.SetPixelOffsetMode(PixelOffsetModeHalf);g.DrawImage(&b,RectF(0,0,float(W),float(H)),0,0,float(fl),float(fh),UnitPixel,&q);
        }
        // Il sort : tout son dessin est poussé vers la droite, l'afficheur cache le reste.
        const int sort=std::clamp(int((1-k)*W+.5f),0,W);std::vector<uint32_t> px(size_t(W)*H,0);for (int y=0;y<H;y++) memcpy(&px[size_t(y)*W+sort],&volPlein[size_t(y)*W],size_t(W-sort)*4);
        v={};v.l=W;v.h=H;Bitmap im(W,H,W*4,PixelFormat32bppARGB,(BYTE*)px.data());
        {
            G g(&im);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAlias);g.TranslateTransform(float(sort),0);g.ScaleTransform(echelle,echelle);
            const float x=VoletM+24,large=l-24-26,haut=VoletM+16,bas=VoletM+h-18;Font nom(police.get(),16,FontStyleBold,UnitPixel),mots(police.get(),20,FontStyleRegular,UnitPixel);StringFormat o(StringFormat::GenericTypographic());o.SetTrimming(StringTrimmingEllipsisWord);
            const uint32_t c=lueur();g.SetClip(RectF(VoletM,haut,l,bas-haut+6));float y=bas;
            for (size_t i=r.size();i-- && y>haut;) {
                RectF z;g.MeasureString(r[i].texte.c_str(),-1,&mots,RectF(0,0,large,130),&o,&z);const bool dit=!r[i].qui.empty() && (!i || r[i-1].qui!=r[i].qui);const float grand=std::ceil(z.Height)+(dit ? 23 : 0)+11,neuf=i+1==r.size() ? arrive : 1;
                if (i+1==r.size()) y+=grand*(1-arrive);y-=grand;
                const float a=neuf*(i+1==r.size() ? 1 : .72f)*std::clamp((y-haut+34)/34,.0f,1.f);if (a<=.01f) continue;   // les plus vieilles s'effacent en arrivant en haut
                float w=y;auto ligne=[&](const std::wstring& s,Font& p,float d,C teint) { SolidBrush n(C(BYTE(190*a),0,0,0)),b(teint);g.DrawString(s.c_str(),-1,&p,RectF(x+1.2f,d+1.4f,large,130),&o,&n);g.DrawString(s.c_str(),-1,&p,RectF(x,d,large,130),&o,&b); };
                if (dit && w<haut-3) w+=23;else if (dit) { auto clair=[&](int s) { return BYTE(min(255,int((c>>s&255)*.75f+72))); };ligne(r[i].qui,nom,w,C(BYTE(255*a),clair(16),clair(8),clair(0)));w+=23; }
                ligne(r[i].texte,mots,w,C(BYTE(255*a),255,255,255));
            }
        }
        copier(im,v);return true;
    }
    // Bannière du haut, 560 x 84 ; 116 tant que les commandes sont au cockpit, avec les touches pour en sortir.
    Vue banniere(uint32_t accent,const std::wstring& note,bool ouvert,float echelle) {
        using namespace Gdiplus;Vue v;v.l=int(std::ceil(560*echelle));const float H=ouvert ? 116.f : 84.f;v.h=int(std::ceil(H*echelle));Bitmap im(v.l,v.h,PixelFormat32bppARGB);
        { G g(&im);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAlias);g.ScaleTransform(echelle,echelle);plein(g,0,0,560,H,0xEB08090B);plein(g,0,0,6,H,accent);ecrire(g,L"Virtualcockpit++",30,31,36,Blanc,0,true);ecrire(g,note,30,63,17,0xFFB9C0C8,0,false,520);
          if (ouvert) { ecrire(g,L"Quitter :",30,93,17,Blanc,0,true);float x=116;for (auto t:{L"HAUT",L"TRIANGLE"}) { const float l=largeur(g,t,16)+22;boite(g,x,80,l,26,6,C(255,38,43,50),col(accent),1.5f);ecrire(g,t,x+l/2,93.5f,16,Blanc,1,true);x+=l+8;if (*t==L'H') ecrire(g,L"+",x+4,93,18,Blanc,1,true),x+=16; } } }
        copier(im,v);return v;
    }
private:
    // De combien écarter les jauges (170..430 au repos) pour qu'elles tiennent entre le bord du contour et une bosse du bas.
    float ecartJauges(const std::vector<Lieu>& b,float f) const {
        float g=-1e9f,m=720;   // bande libre à gauche, commune à toute la hauteur des jauges
        for (float y:{600.f,615.f,630.f}) {
            float v=(y+centreY)/hautY;std::vector<float> x;
            for (size_t i=0;i<b.size();i++) { auto p=b[i],q=b[(i+1)%b.size()];if ((p.y<=v)!=(q.y<=v)) x.push_back(p.x+(v-p.y)/(q.y-p.y)*(q.x-p.x)); }
            if (x.size()<2) continue;
            std::sort(x.begin(),x.end());auto u=[&](float t) { return (t-.5f)*largeX+720; };g=max(g,max(u(x[0]),1440-u(x.back())));if (x.size()>3) m=min(m,u(x[1]));
        }
        float loin=170-(g+22+f),pres=446-m;   // loin : au plus près du bord ; pres : le minimum pour éviter la bosse
        return max(-120.f,min(max(ecart*.55f,pres),loin)); // négatif : contour pointu, on se serre vers le milieu
    }
    std::unique_ptr<Gdiplus::FontFamily> etroite;double volT=0,volA=-9;float volVu=0;uint64_t volNo=0;using FondVolet=std::tuple<float,float,float,uint32_t>;FondVolet volFondCle{};std::tuple<int,int,uint64_t,float,float,FondVolet> volCle{};std::vector<uint8_t> volFond;std::vector<uint32_t> volPlein;std::pair<int,int> volTaille{};double invT=0,invA=-9;float invVu=0;int invMode=0,invAvant=0;bool invOuvre=false;
    float centreY=0,hautY=1,largeX=1440,unite=1,origX=0,origY=0,carte0=0,carte1=1440,carte0V=0,carte1V=1440;std::map<uint64_t,std::unique_ptr<Gdiplus::Bitmap>> dessins;
    wchar_t tampon[32]{};float ecart=0;
    // Le noir derrière les cadrans, colonnes a à b. `l` : largeur du fondu, au début s'il est positif, à la fin s'il est négatif.
    static void noircir(Gdiplus::Bitmap& im,int a,int b,int l,float part=1) {
        using namespace Gdiplus;BitmapData d;Rect r(0,0,int(im.GetWidth()),int(im.GetHeight()));a=std::clamp(a,0,r.Width);b=std::clamp(b,0,r.Width);if (im.LockBits(&r,ImageLockModeRead|ImageLockModeWrite,PixelFormat32bppRGB,&d)!=Ok) return;
        for (int y=0;y<r.Height;y++) { auto o=(uint32_t*)((uint8_t*)d.Scan0+y*d.Stride);const uint32_t c=melange(0x0E1117,0x030304,float(y)/r.Height);for (int x=a;x<b;x++) { int k=l>0 ? x-a : b-1-x,n=std::abs(l);o[x]=k<n ? melange(o[x],c,float(k)/n) : part<1 ? melange(o[x],c,part) : c; } }
        im.UnlockBits(&d);
    }
    // Subwoofer++ dans le noir du bas de l'afficheur agrandi, entre l'huile et l'essence : le nom et l'état, les deux voies, le calage, le niveau. Mêmes couleurs que dans Subwoofer++.
    void caisson(G& g,const Etat& e) {
        using namespace Gdiplus;const float n=e.basses.marche ? std::clamp(max(e.basses.g,e.basses.d),0.f,1.f) : 0,r=lateral(e) ? 28.f : 38.f,x=lateral(e) ? (e.cadran==3 ? lat.d-lat.L*.68f : lat.g+lat.L*.68f) : 720-largeX/2+62+r,y=lateral(e) ? (lat.h+lat.b)/2+(e.cadran==3 ? 122 : 180) : hautY-centreY-52-r;
        if (n>.02f) for (int i=3;i>0;i--) rond(g,x,y,r+i*4*n,col(Rouge,int(46*n)));
        creux(g,x,y,r,C(255,46,50,58),C(255,10,11,14));{ Pen p(col(e.basses.marche ? Rouge : 0xFF6A3034),5.5f);g.DrawEllipse(&p,x-r+3,y-r+3,2*r-6,2*r-6); }
        const float m=r*(.62f+.13f*n);creux(g,x,y,m,C(255,92,98,110),C(255,30,33,40));{ Pen p(C(255,96,103,114),1.6f);g.DrawEllipse(&p,x-m,y-m,2*m,2*m); }   // la membrane avance avec les basses
        const float t=1+.16f*n;for (float s:{-1.f,1.f}) { const float c=x+s*10.5f*t;plein(g,c-8*t,y-2.4f*t,16*t,4.8f*t,Blanc);plein(g,c-2.4f*t,y-8*t,4.8f*t,16*t,Blanc); }
    }
    // Afficheur agrandi translucide : le fond et la carte laissent voir le jeu, mais ce qui se lit (chiffres, aiguilles, trajet, icônes) reste net. `fond` : l'image avant qu'on dessine dessus ; `net` : le trajet et les icônes de la carte, de 0 à 255.
    std::vector<uint32_t> fond;std::vector<uint8_t> net;mutable std::vector<uint8_t> lis;static constexpr int Cerne=230;   // lis : ce qui doit rester net, pour chaque point
    static int distance(const uint8_t* a,const uint8_t* b) { return max(std::abs(a[0]-b[0]),max(std::abs(a[1]-b[1]),std::abs(a[2]-b[2]))); }
    void noterNet(Gdiplus::Bitmap& im) {
        using namespace Gdiplus;BitmapData d;Rect r(0,0,int(im.GetWidth()),int(im.GetHeight()));if (fond.size()!=size_t(r.Width)*r.Height || im.LockBits(&r,ImageLockModeRead,PixelFormat32bppRGB,&d)!=Ok) return;
        net.resize(fond.size());for (int y=0;y<r.Height;y++) { auto s=(const uint8_t*)d.Scan0+y*d.Stride;auto f=(const uint8_t*)&fond[size_t(y)*r.Width];auto o=&net[size_t(y)*r.Width];for (int x=0;x<r.Width;x++,s+=4,f+=4) o[x]=uint8_t(std::clamp((distance(s,f)-24)*5,0,255)); }im.UnlockBits(&d);
    }
    void noterFond(Gdiplus::Bitmap& im,const Etat& e) {
        using namespace Gdiplus;fond.clear();if (!e.grand || e.opacite>=1) return;BitmapData d;Rect r(0,0,int(im.GetWidth()),int(im.GetHeight()));if (im.LockBits(&r,ImageLockModeRead,PixelFormat32bppRGB,&d)!=Ok) return;
        fond.resize(size_t(r.Width)*r.Height);for (int y=0;y<r.Height;y++) memcpy(&fond[size_t(y)*r.Width],(uint8_t*)d.Scan0+y*d.Stride,size_t(r.Width)*4);im.UnlockBits(&d);
    }
    // Sous le cadran et sous la bande du bas la carte ne se voit plus : le blanc qu'on y dessine ne doit pas se confondre avec une carte claire, ni ses icônes revenir à travers.
    void couvrir(int l,int h) {
        if (fond.size()!=size_t(l)*h) return;const bool n=net.size()==fond.size();const int bas=std::clamp(int((528-origY)*unite)+1,0,h);const float x0=(pl.x1-origX)*unite,y0=(pl.y-origY)*unite,r=(pl.R+8)*unite;
        for (int y=0;y<h;y++) { int a=0,b=l;if (y<bas) { const float d=r*r-(y-y0)*(y-y0);if (d<=0) continue;a=std::clamp(int(x0-std::sqrt(d)),0,l);b=std::clamp(int(x0+std::sqrt(d))+1,0,l); }std::fill(&fond[size_t(y)*l]+a,&fond[size_t(y)*l]+b,0xFF08090Bu);if (n) std::fill(&net[size_t(y)*l]+a,&net[size_t(y)*l]+b,uint8_t(0)); }
    }
    // De même sous une carte d'itinéraire blanche. l, h : la taille de l'image.
    void cacher(G& g,float x,float y,float w,float k,float r) {
        using namespace Gdiplus;const int l=cadreL,h=cadreH;if (fond.empty() || fond.size()!=size_t(l)*h) return;Bitmap b(l,h,l*4,PixelFormat32bppRGB,(BYTE*)fond.data());G q(&b);Matrix m;g.GetTransform(&m);q.SetTransform(&m);q.SetSmoothingMode(SmoothingModeAntiAlias);GraphicsPath p;arrondi(p,x,y,w,k,r);SolidBrush s(C(255,8,9,11));q.FillPath(&s,&p);
    }
    // Le cadre, le bord assombri et la vitre : les mêmes à chaque image, donc préparés une fois. Pour chaque point : ce qu'on garde du dessin (0..256), ce qu'on ajoute, et l'opacité.
    struct Point4 { uint16_t garde;uint8_t r,g,b,a; };std::vector<Point4> cadre;int cadreL=0,cadreH=0,cadreF=-1;bool cadreG=false,cadreFini=false;std::vector<Lieu> cadreB;std::vector<float> cadreT;
    void encadrer(const Etat& e,int l,int h,float H,float echelle) {
        using namespace Gdiplus;if (l==cadreL && h==cadreH && e.forme==cadreF && e.fini==cadreFini && e.grand==cadreG && e.trois==cadreT && e.bord.size()==cadreB.size() && std::equal(e.bord.begin(),e.bord.end(),cadreB.begin(),[](Lieu a,Lieu b) { return a.x==b.x && a.y==b.y; })) return;
        cadreL=l;cadreH=h;cadreF=e.forme;cadreFini=e.fini;cadreG=e.grand;cadreB=e.bord;cadreT=e.trois;cadre.assign(size_t(l)*h,{});if (e.fini && e.bord.size()>2) { finir(e,l,h,H,echelle);return; }Bitmap f(l,h,PixelFormat32bppARGB),m(l,h,PixelFormat32bppRGB),t(l,h,PixelFormat32bppARGB);GraphicsPath ecran;contour(ecran,e.bord,e.forme,H,e.forme==6 ? 1.f : e.forme ? 5.f : 27.f);
        auto sur=[&](Bitmap& b,auto peindre) { G g(&b);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform(echelle,echelle);peindre(g); };
        sur(f,[&](G& g) { struct { float r;uint32_t c; } bords[]{{2,0xFF0C0D10},{8,0xFF2B2E34},{14,0xFF0A0B0D},{22,0xFF5C626B},{24,0xFF050607}};int nb=e.forme ? 1 : 5;for (int i=0;i<nb;i++) { GraphicsPath p;contour(p,e.bord,e.forme,H,bords[i].r);SolidBrush s(col(bords[i].c));g.FillPath(&s,&p); } });
        sur(m,[&](G& g) { SolidBrush s(C(255,255,255,255));g.FillPath(&s,&ecran); });
        sur(t,[&](G& g) {
            for (int a=1;a<=18;a++) { Pen q(C(BYTE(7+a/3),0,0,0),a*4.f);q.SetLineJoin(LineJoinRound);g.DrawPath(&q,&ecran); }
            PointF q[]{{0.f,0.f},{CockpitL*.62f,0.f},{CockpitL*.40f,H},{0.f,H}};LinearGradientBrush b(PointF(0,0),PointF(CockpitL*.5f,H),C(24,255,255,255),C(3,255,255,255));g.FillPolygon(&b,q,4);
        });
        BitmapData F,M,T;Rect r(0,0,l,h);f.LockBits(&r,ImageLockModeRead,PixelFormat32bppARGB,&F);m.LockBits(&r,ImageLockModeRead,PixelFormat32bppRGB,&M);t.LockBits(&r,ImageLockModeRead,PixelFormat32bppARGB,&T);
        for (int y=0;y<h;y++) for (int x=0;x<l;x++) {
            auto lit=[&](BitmapData& d) { return (const uint8_t*)d.Scan0+y*d.Stride+x*4; };auto p=lit(F),q=lit(T);float k=lit(M)[0]/255.f,fa=p[3]/255.f*(1-k),v=q[3]/255.f*k;auto ad=[&](int i) { return uint8_t(std::min(255.f,p[i]*fa+q[i]*v)); };
            cadre[size_t(y)*l+x]={uint16_t(k*(1-v)*256+.5f),ad(2),ad(1),ad(0),uint8_t((k+fa)*255+.5f)};
        }
        f.UnlockBits(&F);m.UnlockBits(&M);t.UnlockBits(&T);
    }
    // L'encadrement de l'écran 3D, du bord vers le milieu, pour 1440 de large : lèvre mate, jonc de métal, rainure, verre noir, puis l'image.
    // La lumière vient d'en haut : chaque point est éclairé selon le côté vers lequel sa pente regarde.
    static std::vector<Lieu> lisser(const std::vector<Lieu>& b,float H) {   // les angles deviennent des courbes, à 45 au plus du sommet
        std::vector<Lieu> o;const size_t n=b.size();auto pt=[&](size_t i) { return Lieu{b[i%n].x*CockpitL,b[i%n].y*H}; };
        for (size_t i=0;i<n;i++) {
            Lieu a=pt(i+n-1),s=pt(i),c=pt(i+1);auto vers=[&](Lieu q) { float d=std::hypot(q.x-s.x,q.y-s.y),t=d>0 ? min(.5f,45/d) : 0;return Lieu{s.x+(q.x-s.x)*t,s.y+(q.y-s.y)*t}; };Lieu u=vers(a),v=vers(c);
            for (int k=0;k<=8;k++) { float t=k/8.f,w=1-t;o.push_back({w*w*u.x+2*w*t*s.x+t*t*v.x,w*w*u.y+2*w*t*s.y+t*t*v.y}); }
        }
        return o;
    }
    void finir(const Etat& e,int l,int h,float H,float echelle) {
        using namespace Gdiplus;std::vector<std::vector<Lieu>> tous{lisser(e.bord,H)};Bitmap m(l,h,PixelFormat32bppRGB);
        if (triple(e)) for (int i=0;i<2;i++) { auto& o=tous.emplace_back();for (int a=0;a<96;a++) o.push_back({(e.trois[3*i]+std::cos(a*.06544985f)*e.trois[3*i+2])*CockpitL,e.trois[3*i+1]*H+std::sin(a*.06544985f)*e.trois[3*i+2]*CockpitL}); }
        { G g(&m);g.ScaleTransform(echelle,echelle);SolidBrush s(C(255,255,255,255));for (auto& c:tous) { std::vector<PointF> q;for (auto& p:c) q.push_back({p.x,p.y});g.FillPolygon(&s,q.data(),int(q.size())); } }
        struct Pres { float d=1e9f,x=0,y=0; };std::vector<Pres> D(size_t(l)*h);const float loin=110;   // au-delà, l'encadrement ne change plus rien
        for (auto& c:tous) for (size_t i=0;i<c.size();i++) {
            auto a=c[i],b=c[(i+1)%c.size()];const float ex=b.x-a.x,ey=b.y-a.y,L=ex*ex+ey*ey;if (L<1e-6f) continue;
            const int x0=max(0,int((min(a.x,b.x)-loin)*echelle)),x1=min(l-1,int((max(a.x,b.x)+loin)*echelle)),y0=max(0,int((min(a.y,b.y)-loin)*echelle)),y1=min(h-1,int((max(a.y,b.y)+loin)*echelle));
            for (int y=y0;y<=y1;y++) for (int x=x0;x<=x1;x++) { float X=(x+.5f)/echelle,Y=(y+.5f)/echelle,t=std::clamp(((X-a.x)*ex+(Y-a.y)*ey)/L,0.f,1.f),dx=a.x+t*ex-X,dy=a.y+t*ey-Y,d=dx*dx+dy*dy;auto& p=D[size_t(y)*l+x];if (d<p.d) p={d,dx,dy}; }
        }
        BitmapData M;Rect r(0,0,l,h);m.LockBits(&r,ImageLockModeRead,PixelFormat32bppRGB,&M);
        auto entre=[](float a,float b,float x) { float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t); };
        for (int y=0;y<h;y++) for (int x=0;x<l;x++) {
            const bool dans=((const uint8_t*)M.Scan0+y*M.Stride)[x*4]>127;auto& p=D[size_t(y)*l+x];const float n=std::sqrt(p.d),d0=dans ? n : -n,haut=n>1e-3f && n<1e4f ? -(p.x*.3f+p.y*.95f)/(d0) : 0;   // 1 : ce côté regarde vers le haut
            const float a=std::clamp(d0*echelle+.5f,0.f,1.f);auto& o=cadre[size_t(y)*l+x];if (a<=0) continue;
            if (e.grand) { o={uint16_t(entre(0,3,d0)*a*256),0,uint8_t(46*a*std::exp(-(d0-1.5f)*(d0-1.5f)/2)),0,uint8_t(a*255+.5f)};continue; }   // le HUD n'a ni halo ni contour de couleur : un filet gris très fin, pour finir le bord
            float R=0,B=0,K=0;
            for (int s=-1;s<=1;s++) {   // trois mesures par point : les anneaux restent nets sans marches d'escalier
                const float d=max(0.f,d0+s/(3*echelle));float c=0,bleu=1;
                if (d<8) c=13+30*max(0.f,haut)*(1-d/8)+9*entre(0,2,d);
                else if (d<13) { float e=haut*std::cos(3.14159f*(d-8)/5);c=92+92*max(0.f,e)-62*max(0.f,-e)+70*std::pow(max(0.f,e),8.f);bleu=1.05f; }
                else if (d<15) c=3;
                else c=6*(1-entre(22,34,d));
                const float k=entre(22,34,d)*(1-.5f*(1+.6f*max(0.f,haut))*std::exp(-max(0.f,d-26)/16));R+=c/3;B+=c*bleu/3;K+=k/3;
            }
            const float X=(x+.5f)/echelle/CockpitL,Y=(y+.5f)/echelle/H,v=X<.62f-.22f*Y ? .035f*(1-.8f*(X+Y)/1.4f) : 0;   // le reflet du verre
            const float w=entre(15,22,d0)*max(0.f,v)*255;auto oct=[&](float t) { return uint8_t(std::clamp(t*a,0.f,255.f)); };o={uint16_t(std::clamp(K*a,0.f,1.f)*256),oct(R+w),oct(R*1.01f+w),oct(B+w),uint8_t(a*255+.5f)};
        }
        m.UnlockBits(&M);
    }
    void poser(Gdiplus::Bitmap& im,Vue& v) const {
        using namespace Gdiplus;BitmapData d;Rect r(0,0,v.l,v.h);v.rgba.resize(size_t(v.l)*v.h*4);if (im.LockBits(&r,ImageLockModeRead,PixelFormat32bppRGB,&d)!=Ok) { v={};return; }
        for (int y=0;y<v.h;y++) {
            auto s=(const uint8_t*)d.Scan0+y*d.Stride;auto o=&v.rgba[size_t(y)*v.l*4];auto c=&cadre[size_t(y)*v.l];
            if (dernier.grand) { for (int x=0;x<v.l;x++,s+=4,o+=4,c++) { const int a=c->a;for (int i=0;i<3;i++) { int q=c->g+(s[2-i]*c->garde>>8);if (a && a<255) q=q*255/a;o[i]=uint8_t(min(q,255)); }o[3]=uint8_t(a); }continue; }
            for (int x=0;x<v.l;x++,s+=4,o+=4,c++) { int k=c->garde,R=c->r+(s[2]*k>>8),g=c->g+(s[1]*k>>8),b=c->b+(s[0]*k>>8),a=c->a;if (a<255 && a) R=R*255/a,g=g*255/a,b=b*255/a;o[0]=uint8_t(min(R,255));o[1]=uint8_t(min(g,255));o[2]=uint8_t(min(b,255));o[3]=uint8_t(a); }
        }
        if (dernier.grand && dernier.opacite<1 && fond.size()==size_t(v.l)*v.h) lis.resize(fond.size());
        if (dernier.grand && dernier.opacite<1 && fond.size()==size_t(v.l)*v.h) for (int y=0;y<v.h;y++) {
            auto s=(const uint8_t*)d.Scan0+y*d.Stride;auto f=(const uint8_t*)&fond[size_t(y)*v.l];auto o=&v.rgba[size_t(y)*v.l*4];auto c=&cadre[size_t(y)*v.l];const int op=int(dernier.opacite*256);auto li=&lis[size_t(y)*v.l];
            for (int x=0;x<v.l;x++,s+=4,f+=4,o+=4,c++) {
                // change : ce qui a été dessiné par-dessus la carte. Une icône cachée derrière un cadran ne compte plus.
                const int clair=max(o[0],max(o[1],o[2])),change=std::clamp((distance(s,f)-16)*6,0,256),lisible=max(net.empty() ? 0 : net[size_t(y)*v.l+x]*(256-change)>>8,max(min(change,std::clamp((clair-50)*4,0,256)),min(256,c->g*2)));
                li[x]=uint8_t(min(lisible,255));
            }
        }
        // Un point de plus tout autour, là où c'est sombre : le fond y reste plein, ce qui cerne les textes sur une route claire.
        if (dernier.grand && dernier.opacite<1 && fond.size()==size_t(v.l)*v.h) { const int op=int(dernier.opacite*256),l=v.l;for (int y=0;y<v.h;y++) {
            auto o=&v.rgba[size_t(y)*l*4];auto m=&lis[size_t(y)*l],h=y ? m-l : m,b=y+1<v.h ? m+l : m;
            for (int x=0;x<l;x++,o+=4) { const int g=x ? x-1 : x,d=x+1<l ? x+1 : x,q=max(o[0],max(o[1],o[2]))>90 ? 0 : max(max(int(m[g]),int(m[d])),max(int(h[x]),int(b[x])))*Cerne>>8,k=max(int(m[x]),q);o[3]=uint8_t(o[3]*(op+((256-op)*k>>8))>>8); }
        } }
        im.UnlockBits(&d);
    }
    static void copier(Gdiplus::Bitmap& im,Vue& v) {
        using namespace Gdiplus;BitmapData d;Rect r(0,0,v.l,v.h);v.rgba.resize(size_t(v.l)*v.h*4);if (im.LockBits(&r,ImageLockModeRead,PixelFormat32bppARGB,&d)!=Ok) { v={};return; }
        for (int y=0;y<v.h;y++) { auto s=(const uint8_t*)d.Scan0+y*d.Stride;auto o=&v.rgba[size_t(y)*v.l*4];for (int x=0;x<v.l;x++,s+=4,o+=4) { o[0]=s[2];o[1]=s[1];o[2]=s[0];o[3]=s[3]; } }
        im.UnlockBits(&d);
    }
};
