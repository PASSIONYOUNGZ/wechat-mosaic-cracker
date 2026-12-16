#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

void require(bool ok,string msg){ if(!ok) throw runtime_error(msg); }
int number(string s,int lo,int hi){
    size_t used=0;
    int n=stoi(s,&used);
    require(used==s.size() && n>=lo && n<=hi,"out of range: "+s);
    return n;
}
int param(const char *key,int def,int lo,int hi){
    return getenv(key)?number(getenv(key),lo,hi):def;
}
wstring decode(const char *s){
    wstring t(strlen(s)+1,0);
    size_t n=mbstowcs(t.data(),s,t.size());
    require(n!=size_t(-1),"expected UTF-8");
    t.resize(n);
    return t;
}
struct Image {
    int w,h;
    vector<unsigned char> pixels;
    Image(const char *path){
        auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path,strlen(path),false);
        require(url,"invalid image path");
        auto source=CGImageSourceCreateWithURL(url,nullptr);
        CFRelease(url);
        require(source,"cannot open image");
        auto img=CGImageSourceCreateImageAtIndex(source,0,nullptr);
        CFRelease(source);
        require(img,"cannot decode image");
        w=CGImageGetWidth(img); h=CGImageGetHeight(img);
        require(w>0 && h>0 && 1LL*w*h<=50000000,"image size");
        pixels.resize(w*h*4,255);
        auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,cs,kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(cs);
        require(ctx,"cannot create bitmap");
        CGContextDrawImage(ctx,CGRectMake(0,0,w,h),img);
        CGContextRelease(ctx); CGImageRelease(img);
    }
    int at(int x,int y)const{
        require(0<=x&&x<w&&0<=y&&y<h,"sample outside image");
        auto p=&pixels[4*(y*w+x)];
        return (77*p[0]+150*p[1]+29*p[2]+128)/256;
    }
};

#include "fonts.hpp"
#include "area.hpp"
struct Sample {int x,y,q;};
struct Score {
    int sum=0,worst=0,n=0,pass=0;
    void add(int diff,int tol){
        sum+=diff; worst=max(worst,diff); ++n; pass+=diff<=tol;
    }
};
int main(int argc,char **argv) try {
    setlocale(LC_ALL,"en_US.UTF-8");
    require(argc>=7,"usage: match probe IMAGE X Y W H | match rank|area|scan|digits|fit|pair IMAGE X BASELINE PITCH COUNT [strings ... | clear-image]");
    string mode=argv[1];
    bool area=mode=="area",pairMode=mode=="pair",fit=mode=="fit",numeric=mode=="digits";
    require(area||pairMode||fit||numeric||mode=="scan"||mode=="rank"||mode=="probe","unknown mode");
    Image image(argv[2]);
    int x=number(argv[3],0,image.w-1),y=number(argv[4],0,image.h-1);
    if(mode=="probe"){
        int w=number(argv[5],2,image.w-x),h=number(argv[6],2,image.h-y);
        // Sharp transitions in both directions should recur at one phase.
        vector<int> cols(w),rows(h);
        int nx=0,ny=0;
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            int value=image.at(x+i,y+j);
            if(i&&abs(value-image.at(x+i-1,y+j))>=40){cols[i]++;nx++;}
            if(j&&abs(value-image.at(x+i,y+j-1))>=40){rows[j]++;ny++;}
        }
        int maxBlock=nx>=12&&ny>=12?min({128,w/2,h/2}):0;
        for(int block=maxBlock;block>=2;block--){
            vector<int> a(block),b(block);
            for(int i=0;i<w;i++)a[(x+i)%block]+=cols[i];
            for(int j=0;j<h;j++)b[(y+j)%block]+=rows[j];
            auto ax=max_element(a.begin(),a.end()),ay=max_element(b.begin(),b.end());
            if(*ax>=0.8*nx && *ay>=0.8*ny && *ax> *max_element(cols.begin(),cols.end())
               && *ay> *max_element(rows.begin(),rows.end())){
                printf("BLOCK=%d GX=%ld GY=%ld  edge-share=%.3f,%.3f\n",block,ax-a.begin(),ay-b.begin(),*ax/double(nx),*ay/double(ny));
                return 0;
            }
        }
        if(fractionalGrid(image,x,y,w,h))return 0;
        throw runtime_error("no stable square grid");
    }
    size_t end=0;
    double pitch=stod(argv[5],&end);
    require(end==strlen(argv[5])&&pitch>=3&&pitch<=512,"bad pitch");
    int count=number(argv[6],1,256);
    int size=param("PX",mode=="rank"?clamp(int(round(pitch)),8,256):46,8,256),step=param("BLOCK",16,2,128);
    int gx=param("GX",0,0,step-1),gy=param("GY",0,0,step-1);
    int dx=param("DX",0,0,step-1),dy=param("DY",0,0,step-1);
    int tol=param("TOL",30,0,255),limit=param("TOP",18,1,10000);
    int ink=param("INK",24,0,255),paper=param("PAPER",255,0,255);
    auto gray=shades(ink,paper,param("GAMMA100",131,10,400));
    int bold=param("BOLD",0,0,128);
    vector<int> starts;
    if(getenv("STARTS")){
        istringstream in(getenv("STARTS")); string value;
        while(getline(in,value,',')){
            int start=number(value,0,image.w);
            require(starts.empty()?start==x:start>starts.back(),"check STARTS order and X");
            starts.push_back(start);
        }
        require(int(starts.size())==count+1,"STARTS requires COUNT+1 positions including end");
    }else for(int i=0;i<=count;i++)starts.push_back(x+int(floor(i*pitch+1e-7)));
    auto origin=[&](int i){return starts[i];};
    int top=y-int(round(size*.86)),bottom=y+int(round(size*.13));
    require(top>=0&&bottom<image.h&&origin(count)<=image.w,"row outside image");
    FT_Library lib;
    require(!FT_Init_FreeType(&lib),"FreeType");
    if(mode=="rank"){
        require(argc==8,"rank needs a single clear line");
        return rankFonts(lib,image,y,starts,size,decode(argv[7]));
    }
    auto align=[&](int n,int phase){return n+(phase-n%step+step)%step;};
    vector<vector<Sample>> grid(count);
    if(pairMode)dx=dy=0;
    for(int i=0;i<count&&!fit&&!area;i++){
        for(int u=align(max(0,origin(i)-dx),gx);u+dx<origin(i+1);u+=step)
            for(int v=align(max(0,top-dy),gy);v+dy<=bottom;v+=step)
                grid[i].push_back({u,v,image.at(u+step/2,v+step/2)});
        require(!grid[i].empty(),"empty cell, adjust pitch or block");
    }
    if(pairMode){
        require(argc==8,"pair needs a clear reference");
        Image ref(argv[7]);
        require(image.w==ref.w&&image.h==ref.h,"image sizes differ");
        vector<pair<int,int>> errors;
        int n=0,dark=0;
        for(auto &cell:grid)for(auto p:cell){n++;dark+=abs(p.q-paper)>tol;}
        require(dark>0,"no contrasting samples");
        for(int offset=0;offset<step*step;offset++){
            int d=0;
            for(auto &cell:grid)for(auto p:cell)d+=abs(p.q-ref.at(p.x+offset%step,p.y+offset/step));
            errors.emplace_back(d,offset);
        }
        sort(errors.begin(),errors.end());
        printf("samples=%d contrast=%d\n",n,dark);
        for(int i=0;i<min(4,int(errors.size()));i++)
            printf("DX=%d DY=%d MAE=%.2f\n",errors[i].second%step,errors[i].second/step,errors[i].first/double(n));
        return 0;
    }
    if(getenv("STROKES")){
        require(!area,"STROKES only for point sampling");
        istringstream in(getenv("STROKES"));string item;
        while(getline(in,item,';')){
            auto comma=item.find(',');
            require(comma!=string::npos,"STROKES format x,y;x,y");
            int u=number(item.substr(0,comma),x,origin(count)-1);
            int v=number(item.substr(comma+1),top,bottom);
            auto i=upper_bound(starts.begin(),starts.end(),u)-starts.begin()-1;
            grid[i].push_back({u-dx,v-dy,image.at(u,v)});
        }
    }
    vector<wstring> lines;
    for(int i=7;i<argc;i++){
        auto s=decode(argv[i]);
        require(!s.empty()&&int(s.size())<=count&&(numeric||int(s.size())==count),"check character count");
        if(numeric)require(s.find_first_not_of(L"0123456789")==wstring::npos,"digits only");
        s.resize(count,L' ');lines.push_back(s);
    }
    require(!fit||lines.size()==1,"fit needs one visible line");
    map<wchar_t,FT_Face> fonts;
    const wstring marks=L"，。？！；：、…“”‘’（）,.!?";
    require(getenv("FONT_PATH"),"set FONT_PATH");
    Faces chosen;
    chosen.open(lib,getenv("FONT_PATH"),param("FACE",0,0,INT_MAX));
    chosen.resize(size);
    for(auto f:chosen.all){
        FT_UInt id;
        for(auto c=FT_Get_First_Char(f,&id);id;c=FT_Get_Next_Char(f,c,&id))
            if((c>=0x4e00&&c<=0x9fff)||marks.find(c)!=wstring::npos||(c>=32&&c<=126))fonts[c]=f;
    }
    require(!fonts.empty(),"no usable fonts");
    for(auto &s:lines)for(auto c:s)if(area||c!=' ')require(fonts.count(c),"missing candidate glyph");
    auto render=[&](wchar_t c){return raster(fonts.at(c),c,bold,gray);};
    if(area){
        wstring alphabet;
        for(auto [c,f]:fonts)if(c>=0x4e00||marks.find(c)!=wstring::npos)alphabet+=c;
        require(!alphabet.empty()||!lines.empty(),"no applicable glyphs");
        return areaScan(image,starts,y,top,bottom,paper,step,gx,gy,limit,alphabet,lines,render);
    }
    vector<Score> totals(lines.size());
    for(int i=0;i<count;i++){
        int left=origin(i),right=origin(i+1);
        if(fit){
            auto sample=cellPixels(image,left,right,top,bottom);
            auto best=fitCell(render(lines[0][i]),sample.data(),right-left,top-y,bottom-y);
            printf("%lc x=%d baseline=%d MAE=%.2f\n",lines[0][i],left+best.dx,y+best.dy,best.sum/double(sample.size()));
            continue;
        }
        map<wchar_t,Score> scores;
        auto check=[&](wchar_t c){
            Score score;
            if(c==' '){
                for(auto p:grid[i])score.add(abs(paper-p.q),tol);
            }else{
                auto glyph=render(c);
                for(auto p:grid[i])score.add(abs(glyph(p.x+dx-left,p.y+dy-y)-p.q),tol);
            }
            scores[c]=score;
        };
        for(auto [c,f]:fonts)if(numeric?(c>='0'&&c<='9'):(c>=0x4e00||marks.find(c)!=wstring::npos))check(c);
        if(numeric)check(' ');
        for(auto &s:lines)if(!scores.count(s[i]))check(s[i]);
        require(!scores.empty(),"no applicable glyphs");
        vector<pair<int,wchar_t>> order;
        int compatible=0,contrast=0;
        for(auto p:grid[i])contrast+=abs(p.q-paper)>tol;
        for(auto [c,s]:scores){order.emplace_back(s.sum,c);compatible+=s.worst<=tol;}
        sort(order.begin(),order.end());
        int best=order.front().first;
        printf("%02d x=%d ink=%d/%zu compatible=%d ties=%ld ",i+1,left,contrast,grid[i].size(),compatible,
               count_if(order.begin(),order.end(),[&](auto p){return p.first==best;}));
        for(int j=0;j<min(limit,int(order.size()));j++)
            printf("%lc=%d ",order[j].second==' '?L'∅':order[j].second,order[j].first);
        if(!numeric){
            printf("| punct ");
            for(auto c:marks)if(scores.count(c)&&scores[c].worst<=tol)printf("%lc=%d ",c,scores[c].sum);
            if(scores.count(L'，')&&scores.count(L'的')&&scores[L'，'].worst<=tol
               &&scores[L'的'].worst<=tol&&scores[L'，'].sum==scores[L'的'].sum)
                printf("[，/的 同分，检查分句 / tied, check clause boundary] ");
        }
        for(size_t j=0;j<lines.size();j++){
            auto c=lines[j][i];auto s=scores[c];auto &t=totals[j];
            printf("| %lc sum=%d max=%d",c==' '?L'∅':c,s.sum,s.worst);
            if(!numeric&&s.worst<=tol&&marks.find(c)==wstring::npos){
                wstring tied;
                for(auto mark:marks)if(scores.count(mark)&&scores[mark].worst<=tol&&scores[mark].sum==s.sum)tied+=mark;
                if(!tied.empty())printf(" 同分标点/tied-punctuation=%ls",tied.c_str());
            }
            t.n+=s.n;t.pass+=s.pass;t.sum+=s.sum;t.worst=max(t.worst,s.worst);
        }
        puts("");
    }
    if(!fit)for(size_t i=0;i<lines.size();i++){
        auto t=totals[i];
        printf("[%ls] within=%d/%d tol=%d sum=%d max=%d\n",lines[i].c_str(),t.pass,t.n,tol,t.sum,t.worst);
    }
    return 0;
} catch(const exception &e){cerr<<"match: "<<e.what()<<"\n"; return 1;}
