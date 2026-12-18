#include "gdiplus.hpp"
#include <cstring>
#include <map>
#include <unordered_map>

namespace Gdiplus {
std::string utf8(const std::wstring& text){
    std::string out;
    for(wchar_t w:text){
        const unsigned c=unsigned(w);
        if(c<0x80)out+=char(c);
        else if(c<0x800){out+=char(0xc0|c>>6);out+=char(0x80|(c&63));}
        else if(c<0x10000){out+=char(0xe0|c>>12);out+=char(0x80|(c>>6&63));out+=char(0x80|(c&63));}
        else{out+=char(0xf0|c>>18);out+=char(0x80|(c>>12&63));out+=char(0x80|(c>>6&63));out+=char(0x80|(c&63));}
    }
    return out;
}
void GraphicsPath::AddArc(float x,float y,float w,float h,float from,float sweep){
    const float rx=w/2,ry=h/2,cx=x+rx,cy=y+ry;
    const int parts=std::max(1,int(std::ceil(std::abs(sweep)/90)));
    const float step=sweep/parts*float(M_PI)/180,k=4.f/3*std::tan(step/4);
    float a=from*float(M_PI)/180;
    const PointF first(cx+rx*std::cos(a),cy+ry*std::sin(a));
    start(first);
    for(int i=0;i<parts;++i,a+=step){
        const float b=a+step,ca=std::cos(a),sa=std::sin(a),cb=std::cos(b),sb=std::sin(b);
        steps.push_back({'C',{{cx+rx*(ca-k*sa),cy+ry*(sa+k*ca)},{cx+rx*(cb+k*sb),cy+ry*(sb-k*cb)},{cx+rx*cb,cy+ry*sb}}});
    }
    // A full turn ends just where it began: the least gap is a corner, whose
    // mitre sticks out.
    if(std::abs(sweep)>=360)steps.back().p[2]=first;
}
Bitmap::Bitmap(int w,int h,int){
    const BRect frame(0,0,w-1,h-1);
    pixels=new BBitmap(frame,B_RGB32,true);
    pen=new BView(frame,"pen",B_FOLLOW_NONE,B_WILL_DRAW|B_SUBPIXEL_PRECISE);
    pixels->AddChild(pen);
}
Bitmap::~Bitmap(){delete pixels;}

namespace {
void prepare(BView* v){
    v->SetDrawingMode(B_OP_ALPHA);
    v->SetBlendingMode(B_PIXEL_ALPHA,B_ALPHA_OVERLAY);
    v->SetLineMode(B_BUTT_CAP,B_MITER_JOIN);
}
// A step is told from another by all that it draws with.
struct Hash {
    uint64_t value;
    explicit Hash(int kind):value(0xcbf29ce484222325u+uint64_t(kind)){}
    Hash& add(uint64_t v){value=(value^v)*0x9e3779b97f4a7c15u;value^=value>>29;return *this;}
    Hash& add(float f){uint32_t bits;std::memcpy(&bits,&f,4);return add(uint64_t(bits));}
    Hash& add(PointF p){return add(p.X).add(p.Y);}
    Hash& add(BRect r){return add(r.left).add(r.top).add(r.right).add(r.bottom);}
    Hash& add(Color c){return add(uint64_t(c.argb));}
    Hash& add(const Brush& b,PointF from,PointF to){
        add(b.from);
        return b.gradient?add(b.to).add(from).add(to):*this;
    }
    Hash& add(const std::string& s){for(unsigned char c:s)add(uint64_t(c));return add(uint64_t(s.size()));}
};
PointF point(BPoint p){return {p.x,p.y};}
BRect grown(BRect r,float more){return {r.left-more,r.top-more,r.right+more,r.bottom+more};}
BGradientLinear ramp(const Brush& b,PointF from,PointF to){
    BGradientLinear g(BPoint(from.X,from.Y),BPoint(to.X,to.Y));
    g.AddColor(b.from.be(),0);g.AddColor(b.to.be(),255);
    return g;
}
}
BRegion Drawing::changed(const Drawing& before)const{
    // The steps both have, in the same order, leave the same pixels wherever no
    // other step drew, so those others' areas are what changed. The nth of
    // some equal steps stands for the nth before; of these pairs the longest
    // rising row is taken.
    std::unordered_map<uint64_t,std::vector<int>> places;
    for(int i=int(before.steps.size())-1;i>=0;--i)places[before.steps[i].hash].push_back(i);
    const int count=int(steps.size());
    std::vector<int> pair(count,-1),last(count,-1),ends;
    for(int i=0;i<count;++i){
        auto found=places.find(steps[i].hash);
        if(found==places.end()||found->second.empty())continue;
        pair[i]=found->second.back();found->second.pop_back();
        const auto end=std::lower_bound(ends.begin(),ends.end(),pair[i],[&](int a,int b){return pair[a]<b;});
        if(end!=ends.begin())last[i]=*(end-1);
        if(end==ends.end())ends.push_back(i);else *end=i;
    }
    std::vector<bool> kept(count),stayed(before.steps.size());
    for(int i=ends.empty()?-1:ends.back();i>=0;i=last[i])kept[i]=stayed[pair[i]]=true;
    // In squares, as a region of many small parts is slow to draw in.
    constexpr int side=16;
    std::map<int,std::vector<std::pair<int,int>>> rows;
    auto mark=[&](const Step& step){
        for(const BRect& r:step.areas){
            const int l=std::max(0,int(std::floor(r.left))),o=std::max(0,int(std::floor(r.top)));
            const int e=int(std::ceil(r.right)),u=int(std::ceil(r.bottom));
            if(e<l||u<o)continue;
            for(int row=o/side;row<=u/side;++row)rows[row].push_back({l/side,e/side});
        }
    };
    for(int i=0;i<count;++i)if(!kept[i])mark(steps[i]);
    for(size_t i=0;i<before.steps.size();++i)if(!stayed[i])mark(before.steps[i]);
    BRegion out;
    for(auto& [row,runs]:rows){
        std::sort(runs.begin(),runs.end());
        for(size_t i=0;i<runs.size();){
            auto [from,to]=runs[i];
            for(++i;i<runs.size()&&runs[i].first<=to+1;++i)to=std::max(to,runs[i].second);
            out.Include(BRect(from*side,row*side,to*side+side-1,row*side+side-1));
        }
    }
    return out;
}
void Drawing::paint(Bitmap& bitmap,const BRegion& where)const{
    if(where.CountRects()==0)return;
    BView* v=bitmap.pen;
    bitmap.pixels->Lock();
    prepare(v);
    const Clip* now=nullptr;
    int depth=0;
    for(const Step& step:steps){
        // Each step is clipped to its own part alone: a gradient takes as long
        // for every rectangle of the clipping as for the first.
        BRegion in;
        for(const BRect& r:step.areas)in.Include(BRect(std::floor(r.left),std::floor(r.top),std::ceil(r.right),std::ceil(r.bottom)));
        in.IntersectWith(&where);
        if(in.CountRects()==0)continue;
        if(step.clip.get()!=now){
            for(;depth;--depth)v->PopState();
            now=step.clip.get();
            std::vector<const Clip*> chain;
            for(auto* c=now;c;c=c->under.get())chain.push_back(c);
            // Haiku keeps one clipping a state, and draws in what it shares with
            // those under it: the last step's goes first, and the next ones' is
            // set in a state of its own, over the clip's.
            v->ConstrainClippingRegion(nullptr);
            for(;!chain.empty();chain.pop_back(),++depth){v->PushState();chain.back()->apply(v);}
            if(now){v->PushState();++depth;}
        }
        v->ConstrainClippingRegion(&in);step.draw(v);
    }
    for(;depth;--depth)v->PopState();
    v->ConstrainClippingRegion(nullptr);
    v->Sync();bitmap.pixels->Unlock();
}
Graphics::Graphics(Bitmap* b):target(b),v(b->pen){target->pixels->Lock();prepare(v);}
Graphics::~Graphics(){
    while(!saved.empty())Restore(0);
    if(v){v->Sync();target->pixels->Unlock();}
}
template<class F> void Graphics::put(uint64_t hash,std::vector<BRect> areas,F draw){
    if(drawing)drawing->steps.push_back({Hash(0).add(hash).add(clip?clip->hash:0).value,clip,std::move(areas),std::move(draw)});
    else draw(v);
}
template<class F> void Graphics::cut(uint64_t hash,F apply){
    if(drawing)clip=std::make_shared<Drawing::Clip>(Drawing::Clip{clip,Hash(0).add(hash).add(clip?clip->hash:0).value,std::move(apply)});
    else apply(v);
}
void Graphics::shape(const GraphicsPath& path,const Transform& t,BShape& out){
    for(const auto& s:path.steps){
        if(s.kind=='M')out.MoveTo(t.at(s.p[0]));
        else if(s.kind=='L')out.LineTo(t.at(s.p[0]));
        else if(s.kind=='C')out.BezierTo(t.at(s.p[0]),t.at(s.p[1]),t.at(s.p[2]));
        else out.Close();
    }
}
std::vector<PointF> Graphics::points(const GraphicsPath& path)const{
    std::vector<PointF> out;
    for(const auto& s:path.steps)for(int i=0;i<(s.kind=='C'?3:s.kind=='Z'?0:1);++i)out.push_back(point(at(s.p[i])));
    return out;
}
BRect Graphics::around(const std::vector<PointF>& points,float more){
    if(points.empty())return {};
    BRect r(points[0].X,points[0].Y,points[0].X,points[0].Y);
    for(auto p:points){
        r.left=std::min(r.left,p.X);r.top=std::min(r.top,p.Y);
        r.right=std::max(r.right,p.X);r.bottom=std::max(r.bottom,p.Y);
    }
    return grown(r,more);
}
namespace {
uint64_t outline(Hash h,const std::vector<PointF>& points,size_t steps){
    h.add(uint64_t(steps));
    for(auto p:points)h.add(p);
    return h.value;
}
}
void Graphics::Clear(Color c){
    put(Hash(1).add(c).value,{BRect(0,0,16383,16383)},[c](BView* v){
        auto solid=c.be();solid.alpha=255;
        v->SetHighColor(solid);v->FillRect(v->Bounds());
    });
}
int Graphics::Save(){saved.push_back({t,clip});if(v)v->PushState();return int(saved.size());}
void Graphics::Restore(int){
    if(saved.empty())return;
    t=saved.back().t;clip=saved.back().clip;saved.pop_back();if(v)v->PopState();
}
void Graphics::SetClip(const RectF& r){
    const BRect in=area(r.X,r.Y,r.Width,r.Height);
    cut(Hash(2).add(in).value,[in](BView* v){v->ClipToRect(in);});
}
void Graphics::SetClip(const GraphicsPath* path,CombineMode){
    cut(outline(Hash(3),points(*path),path->steps.size()),[path=*path,t=t](BView* v){
        BShape s;shape(path,t,s);v->MovePenTo(B_ORIGIN);v->ClipToShape(&s);
    });
}
void Graphics::FillRectangle(const Brush* b,float a,float c,float w,float h){
    if(w<=0||h<=0)return;
    const PointF from=point(at(b->a)),to=point(at(b->b));
    BRect r=area(a,c,w,h);
    if(b->gradient){
        // Haiku fills a gradient in whole pixels: to the nearest ones, so that
        // what lies between two, as between the keys, stays.
        const float l=std::round(x(a)),o=std::round(y(c));
        r=BRect(l,o,std::max(l,std::round(x(a+w))-1),std::max(o,std::round(y(c+h))-1));
    }
    put(Hash(4).add(*b,from,to).add(r).value,{grown(r,2)},[b=*b,from,to,r](BView* v){
        if(b.gradient)v->FillRect(r,ramp(b,from,to));
        else{v->SetHighColor(b.from.be());v->FillRect(r);}
    });
}
void Graphics::DrawLine(const Pen* p,float a,float b,float c,float d){
    const BPoint from=at({a,b}),to=at({c,d});
    const float width=p->width*t.sy;
    put(Hash(5).add(p->color).add(width).add(point(from)).add(point(to)).value,{around({point(from),point(to)},width+2)},
        [ink=p->color,width,from,to](BView* v){v->SetHighColor(ink.be());v->SetPenSize(width);v->StrokeLine(from,to);});
}
void Graphics::FillEllipse(const Brush* b,float a,float c,float w,float h){
    GraphicsPath path;path.AddEllipse(a,c,w,h);FillPath(b,&path);
}
void Graphics::DrawArc(const Pen* p,float a,float b,float w,float h,float from,float sweep){
    if(sweep==0)return;
    GraphicsPath path;path.AddArc(a,b,w,h,from,sweep);
    if(std::abs(sweep)>=360)path.CloseFigure();
    DrawPath(p,&path);
}
void Graphics::FillPath(const Brush* b,const GraphicsPath* path){
    const PointF from=point(at(b->a)),to=point(at(b->b));
    const auto all=points(*path);
    put(outline(Hash(6).add(*b,from,to),all,path->steps.size()),{around(all,2)},[b=*b,from,to,path=*path,t=t](BView* v){
        BShape s;shape(path,t,s);v->MovePenTo(B_ORIGIN);
        if(b.gradient)v->FillShape(&s,ramp(b,from,to));
        else{v->SetHighColor(b.from.be());v->FillShape(&s);}
    });
}
void Graphics::DrawPath(const Pen* p,const GraphicsPath* path){
    const auto all=points(*path);
    const float width=p->width*t.sy;
    put(outline(Hash(7).add(p->color).add(width),all,path->steps.size()),{around(all,2*width+2)},
        [ink=p->color,width,path=*path,t=t](BView* v){
            BShape s;shape(path,t,s);v->SetHighColor(ink.be());v->SetPenSize(width);
            v->MovePenTo(B_ORIGIN);v->StrokeShape(&s);
        });
}
void Graphics::FillPolygon(const Brush* b,const PointF* points,int count){
    GraphicsPath path;
    for(int i=0;i+1<count;++i)path.AddLine(points[i].X,points[i].Y,points[i+1].X,points[i+1].Y);
    path.CloseFigure();FillPath(b,&path);
}
void Graphics::DrawBezier(const Pen* p,PointF a,PointF b,PointF c,PointF d){
    GraphicsPath path;path.AddBezier(a.X,a.Y,b.X,b.Y,c.X,c.Y,d.X,d.Y);DrawPath(p,&path);
}
void Graphics::DrawBezier(const Color* colors,int count,float width,PointF a,PointF b,PointF c,PointF d){
    const BPoint p[]={at(a),at(b),at(c),at(d)};
    const float pen=width*t.sy;
    std::vector<Color> inks(colors,colors+count);
    Hash h(8);h.add(pen);
    for(auto q:p)h.add(point(q));
    for(auto ink:inks)h.add(ink);
    // It lies aslant, so its area is that of its parts.
    std::vector<BRect> areas;
    constexpr int parts=24;
    auto on=[&](float s){
        const float u=1-s,i=u*u*u,j=3*u*u*s,k=3*u*s*s,l=s*s*s;
        return PointF(i*p[0].x+j*p[1].x+k*p[2].x+l*p[3].x,i*p[0].y+j*p[1].y+k*p[2].y+l*p[3].y);
    };
    for(int i=0;i<parts;++i)areas.push_back(around({on(i/float(parts)),on((i+1)/float(parts))},pen+3));
    put(h.value,std::move(areas),[inks=std::move(inks),pen,a=p[0],b=p[1],c=p[2],d=p[3]](BView* v){
        BGradientLinear along(a,d);
        for(size_t i=0;i<inks.size();++i)along.AddColor(inks[i].be(),255.f*i/(inks.size()-1));
        BShape s;s.MoveTo(a);s.BezierTo(b,c,d);
        v->SetPenSize(pen);v->MovePenTo(B_ORIGIN);v->StrokeShape(&s,along);
    });
}
void Graphics::DrawImage(Bitmap* image,const RectF& r){
    // Scaled once and kept, as the same picture is drawn in every frame.
    const int w=std::max(1,int(std::lround(r.Width*t.sx))),h=std::max(1,int(std::lround(r.Height*t.sy)));
    auto& kept=image->scaled;
    if(!kept||kept->width()!=w||kept->height()!=h){
        kept=std::make_unique<Bitmap>(w,h);
        kept->pixels->Lock();
        kept->pen->DrawBitmap(image->pixels,image->pixels->Bounds(),kept->pixels->Bounds(),B_FILTER_BITMAP_BILINEAR);
        kept->pen->Sync();kept->pixels->Unlock();
    }
    const BPoint where(std::round(x(r.X)),std::round(y(r.Y)));
    put(Hash(9).add(uint64_t(reinterpret_cast<uintptr_t>(image))).add(point(where)).add(float(w)).add(float(h)).value,
        {BRect(where.x,where.y,where.x+w,where.y+h)},[from=kept->pixels,where](BView* v){
            v->SetDrawingMode(B_OP_COPY);v->DrawBitmap(from,where);v->SetDrawingMode(B_OP_ALPHA);
        });
}
namespace {
struct Face {BFont font;float ascent,descent;};
const Face& face(const wchar_t* family,float size,int weight){
    static std::unordered_map<std::string,Face> faces;
    const std::wstring name(family);
    const int kind=name==L"Georgia"?1:name==L"Consolas"?2:0;
    const std::string key=std::to_string(kind)+'/'+std::to_string(weight)+'/'+std::to_string(size);
    auto found=faces.find(key);
    if(found!=faces.end())return found->second;
    if(faces.size()>512)faces.clear();
    static const char* families[]={"Noto Sans","Noto Serif","Noto Sans Mono"};
    // GDI+ counts bold as 1 and italic as 2.
    const char* style=weight==1?"SemiBold":weight==2?"Italic":"Regular";
    Face f{BFont(kind==2?be_fixed_font:weight==1?be_bold_font:be_plain_font),0,0};
    f.font.SetFamilyAndStyle(families[kind],style);
    // Noto is wider than the fonts the layout was drawn for.
    f.font.SetSize(size*(kind==2?.88f:kind==1?.92f:.93f));
    f.font.SetSpacing(B_BITMAP_SPACING);f.font.SetSpacing(B_STRING_SPACING);
    font_height h;f.font.GetHeight(&h);f.ascent=h.ascent;f.descent=h.descent;
    return faces.emplace(key,f).first->second;
}
}
void Graphics::DrawText(const std::wstring& s,const wchar_t* family,float size,int weight,int align,const RectF& box,Color c){
    const float w=box.Width*t.sx,pad=size*t.sy/6;
    const auto& f=face(family,size*t.sy,weight);
    BString text(utf8(s).c_str());
    static std::unordered_map<std::string,float> widths;
    if(widths.size()>4096)widths.clear();
    const std::string key=std::to_string(reinterpret_cast<uintptr_t>(&f))+text.String();
    auto known=widths.find(key);
    float length=known!=widths.end()?known->second:(widths[key]=f.font.StringWidth(text.String()));
    if(length>w){f.font.TruncateString(&text,B_TRUNCATE_END,w);length=f.font.StringWidth(text.String());}
    const float left=x(box.X)+(align==1?(w-length)/2:align==2?std::max(0.f,w-length-pad):std::min(pad,std::max(0.f,w-length)));
    const float base=y(box.Y)+(box.Height*t.sy+f.ascent-f.descent)/2;
    const BPoint where(std::round(left),std::round(base));
    const float em=size*t.sy;
    put(Hash(10).add(std::string(text.String())).add(std::string(utf8(family))).add(em).add(uint64_t(weight)).add(c).add(point(where)).value,
        {BRect(where.x-em/2,where.y-f.ascent-em/4,where.x+length+em/2,where.y+f.descent+em/4)},
        [font=f.font,text,c,where](BView* v){
            v->SetFont(&font);v->SetHighColor(c.be());v->DrawString(text.String(),where);
        });
}
}
