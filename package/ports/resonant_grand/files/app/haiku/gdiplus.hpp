// The part of GDI+ that Studio draws with, over Haiku's BView.
// Coordinates are scaled here, as only translation and scale are used.
#pragma once
#include <Bitmap.h>
#include <Font.h>
#include <GradientLinear.h>
#include <Region.h>
#include <Shape.h>
#include <String.h>
#include <View.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

enum {PixelFormat32bppPARGB};

namespace Gdiplus {
std::string utf8(const std::wstring& text);

struct PointF {float X=0,Y=0;PointF()=default;PointF(float x,float y):X(x),Y(y){}};
struct RectF {
    float X=0,Y=0,Width=0,Height=0;
    RectF()=default;
    RectF(float x,float y,float w,float h):X(x),Y(y),Width(w),Height(h){}
    float GetRight()const{return X+Width;}
    float GetBottom()const{return Y+Height;}
    bool Contains(float x,float y)const{return x>=X&&x<X+Width&&y>=Y&&y<Y+Height;}
};
struct Color {
    unsigned argb=0;
    Color(unsigned c):argb(c){}
    rgb_color be()const{return {uint8(argb>>16),uint8(argb>>8),uint8(argb),uint8(argb>>24)};}
};
struct Pen {Color color;float width;Pen(Color c,float w=1):color(c),width(w){}};
struct Brush {
    Color from,to;PointF a,b;bool gradient;
    Brush(Color c):from(c),to(c),gradient(false){}
    Brush(PointF p,PointF q,Color c,Color d):from(c),to(d),a(p),b(q),gradient(true){}
};
struct SolidBrush:Brush {explicit SolidBrush(Color c):Brush(c){}};
struct LinearGradientBrush:Brush {
    LinearGradientBrush(PointF p,PointF q,Color c,Color d):Brush(p,q,c,d){}
};

class GraphicsPath {
    friend class Graphics;
    struct Step {char kind;PointF p[3];};
    std::vector<Step> steps;
    bool open=false;
    void start(PointF p){
        steps.push_back({open?'L':'M',{p,{},{}}});open=true;
    }
public:
    void AddLine(float x,float y,float a,float b){start({x,y});steps.push_back({'L',{{a,b},{},{}}});}
    void AddBezier(float x,float y,float a,float b,float c,float d,float e,float f){
        start({x,y});steps.push_back({'C',{{a,b},{c,d},{e,f}}});
    }
    void AddArc(float x,float y,float w,float h,float from,float sweep);
    void AddEllipse(float x,float y,float w,float h){AddArc(x,y,w,h,0,360);CloseFigure();}
    void StartFigure(){open=false;}
    void CloseFigure(){if(open)steps.push_back({'Z',{}});open=false;}
};

class Bitmap {
    friend class Graphics;
    friend class Drawing;
    BBitmap* pixels;
    BView* pen;
    std::unique_ptr<Bitmap> scaled;
public:
    Bitmap(int w,int h,int format=0);
    ~Bitmap();
    Bitmap(const Bitmap&)=delete;
    Bitmap& operator=(const Bitmap&)=delete;
    BBitmap* be()const{return pixels;}
    int width()const{return pixels->Bounds().IntegerWidth()+1;}
    int height()const{return pixels->Bounds().IntegerHeight()+1;}
};
enum CombineMode {CombineModeIntersect};

// What a frame is drawn with, step by step, kept so that the next one is
// painted only where its steps differ.
class Drawing {
    friend class Graphics;
    using Draw=std::function<void(BView*)>;
    struct Clip {std::shared_ptr<const Clip> under;uint64_t hash;Draw apply;};
    struct Step {uint64_t hash;std::shared_ptr<const Clip> clip;std::vector<BRect> areas;Draw draw;};
    std::vector<Step> steps;
public:
    // The pixels that may differ from before's.
    BRegion changed(const Drawing& before)const;
    // Paints those in where, over what before left in the bitmap.
    void paint(Bitmap& bitmap,const BRegion& where)const;
};

// Draws on a bitmap at once, or into a Drawing.
class Graphics {
    struct Transform {float sx=1,sy=1,tx=0,ty=0;BPoint at(PointF p)const{return {p.X*sx+tx,p.Y*sy+ty};}};
    struct State {Transform t;std::shared_ptr<const Drawing::Clip> clip;};
    Bitmap* target=nullptr;
    BView* v=nullptr;
    Drawing* drawing=nullptr;
    Transform t;
    std::shared_ptr<const Drawing::Clip> clip;
    std::vector<State> saved;
    float x(float a)const{return a*t.sx+t.tx;}
    float y(float a)const{return a*t.sy+t.ty;}
    BPoint at(PointF p)const{return t.at(p);}
    BRect area(float a,float b,float w,float h)const{return {x(a),y(b),x(a+w)-1,y(b+h)-1};}
    std::vector<PointF> points(const GraphicsPath& path)const;
    static void shape(const GraphicsPath& path,const Transform& t,BShape& out);
    static BRect around(const std::vector<PointF>& points,float more);
    template<class F> void put(uint64_t hash,std::vector<BRect> areas,F draw);
    template<class F> void cut(uint64_t hash,F apply);
public:
    explicit Graphics(Bitmap* b);
    explicit Graphics(Drawing& d):drawing(&d){}
    ~Graphics();
    void Clear(Color c);
    void TranslateTransform(float a,float b){t.tx+=a*t.sx;t.ty+=b*t.sy;}
    void ScaleTransform(float a,float b){t.sx*=a;t.sy*=b;}
    int Save();
    void Restore(int state);
    void SetClip(const RectF& r);
    void SetClip(const GraphicsPath* path,CombineMode);
    void FillRectangle(const Brush* b,float a,float c,float w,float h);
    void DrawLine(const Pen* p,float a,float b,float c,float d);
    void FillEllipse(const Brush* b,float a,float c,float w,float h);
    void DrawArc(const Pen* p,float a,float b,float w,float h,float from,float sweep);
    void FillPath(const Brush* b,const GraphicsPath* path);
    void DrawPath(const Pen* p,const GraphicsPath* path);
    void FillPolygon(const Brush* b,const PointF* points,int count);
    void DrawBezier(const Pen* p,PointF a,PointF b,PointF c,PointF d);
    // In colours evenly apart along it, where GDI+ has one.
    void DrawBezier(const Color* colors,int count,float width,PointF a,PointF b,PointF c,PointF d);
    void DrawImage(Bitmap* image,const RectF& r);
    // One line, centred in the height, cut with an ellipsis. align: 0 left, 1 centre, 2 right.
    void DrawText(const std::wstring& s,const wchar_t* family,float size,int weight,int align,const RectF& box,Color c);
};
}
