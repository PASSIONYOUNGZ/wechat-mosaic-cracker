#pragma once
#include <array>
#include <set>
#include FT_OUTLINE_H
#include FT_MULTIPLE_MASTERS_H

using Palette=array<int,256>;
Palette shades(int ink,int paper,int gamma){
    Palette gray;
    for(int i=0;i<256;i++)gray[i]=lround(paper+(ink-paper)*pow(i/255.,gamma/100.));
    return gray;
}
auto raster(FT_Face f,wchar_t c,int bold,const Palette &gray){
    require(!FT_Load_Char(f,c,FT_LOAD_NO_HINTING|FT_LOAD_NO_BITMAP),"load outline");
    auto g=f->glyph;
    if(bold){
        require(!FT_Outline_Embolden(&g->outline,bold),"embolden");
        FT_Outline_Translate(&g->outline,-bold/2,-bold/2);
    }
    require(!FT_Render_Glyph(g,FT_RENDER_MODE_NORMAL),"glyph render");
    return [g,&gray](int u,int v){
        u-=g->bitmap_left; v+=g->bitmap_top;
        const auto &m=g->bitmap;
        return gray[unsigned(u)<m.width&&unsigned(v)<m.rows?m.buffer[v*m.pitch+u]:0];
    };
}

vector<filesystem::path> fontFiles(const filesystem::path &path){
    if(!filesystem::is_directory(path))return {path};
    vector<filesystem::path> out;
    for(auto &e:filesystem::directory_iterator(path)){
        string ext=e.path().extension();
        for(char &c:ext)c=tolower((unsigned char)c);
        if(e.is_regular_file()&&(ext==".woff2"||ext==".ttf"||ext==".otf"||ext==".ttc"||ext==".otc"))
            out.push_back(e.path());
    }
    sort(out.begin(),out.end());
    return out;
}
struct Faces {
    vector<FT_Face> all;
    string label;
    ~Faces(){ for(auto f:all)FT_Done_Face(f); }
    void open(FT_Library lib,const string &path,int index){
        for(auto &p:fontFiles(path)){
            FT_Face f;
            require(!FT_New_Face(lib,p.c_str(),index,&f),"bad font or face: "+p.string());
            all.push_back(f);
            string name=string(f->family_name?f->family_name:"?")+" "+(f->style_name?f->style_name:"?");
            require(label.empty()||label==name,"mixed FONT_PATH directory, use EXTRA_FONTS instead");
            label=name;
        }
        require(!all.empty(),"empty font directory");
    }
    void resize(int px){
        for(auto f:all)require(!FT_Set_Pixel_Sizes(f,0,px),"font size");
    }
    FT_Face find(wchar_t c)const{
        for(auto i=all.rbegin();i!=all.rend();++i)if(FT_Get_Char_Index(*i,c))return *i;
        return nullptr;
    }
};

struct FitResult {int sum=INT_MAX,dx=0,dy=0;};
template<class Glyph>
FitResult fitCell(Glyph glyph,const unsigned char *sample,int width,int top,int bottom){
    FitResult best;
    for(int dx=-3;dx<=3;dx++)for(int dy=-4;dy<=4;dy++){
        int d=0;
        const auto *p=sample;
        for(int v=top;v<=bottom&&d<best.sum;v++)
            for(int u=0;u<width;u++)d+=abs(glyph(u-dx,v-dy)-*p++);
        if(d<best.sum)best={d,dx,dy};
    }
    return best;
}
vector<unsigned char> cellPixels(const Image &im,int left,int right,int top,int bottom){
    vector<unsigned char> data;
    for(int v=top;v<=bottom;v++)for(int u=left;u<right;u++)data.push_back(im.at(u,v));
    return data;
}
int rankFonts(FT_Library lib,const Image &im,int y,const vector<int>& starts,int center,const wstring &line){
    require(line.size()+1==starts.size()&&line.size()<=32,"rank needs 2-32 visible characters matching count");
    set<wchar_t> distinct;
    for(auto c:line)if(c>=0x4e00&&c<=0x9fff)distinct.insert(c);
    require(distinct.size()>=2,"need at least two different clear Han characters");
    int top=y-lround(center*.86),bottom=y+lround(center*.13);
    vector<vector<unsigned char>> samples;
    vector<unsigned char> values;
    for(size_t i=0;i<line.size();i++){
        samples.push_back(cellPixels(im,starts[i],starts[i+1],top,bottom));
        values.insert(values.end(),samples.back().begin(),samples.back().end());
    }
    sort(values.begin(),values.end());
    int low=values[values.size()/100],high=values[values.size()-1-values.size()/100];
    require(high-low>=40,"low contrast in calibration line");
    bool light=values[values.size()/2]>(low+high)/2;
    int ink=param("INK",light?low:high,0,255),paper=param("PAPER",light?high:low,0,255);
    set<pair<string,int>> choices;
    auto add=[&](const filesystem::path &path){
        if(!filesystem::exists(path))return;
        auto key=filesystem::absolute(path).string();
        if(filesystem::is_directory(path)){choices.emplace(key,0);return;}
        FT_Face f;
        if(FT_New_Face(lib,path.c_str(),-1,&f))return;
        int count=f->num_faces;
        FT_Done_Face(f);
        for(int i=0;i<count;i++){
            choices.emplace(key,i);
            if(FT_New_Face(lib,path.c_str(),i,&f))continue;
            // Store the named instance in FreeType's face index so PROFILE replays it.
            FT_MM_Var *axes=nullptr;
            if(FT_HAS_MULTIPLE_MASTERS(f)&&!FT_Get_MM_Var(f,&axes)){
                for(FT_UInt j=0;j<axes->num_namedstyles&&j<32767;j++){
                    bool isDefault=true;
                    for(FT_UInt a=0;a<axes->num_axis;a++)
                        if(axes->namedstyle[j].coords[a]!=axes->axis[a].def)isDefault=false;
                    if(!isDefault)choices.emplace(key,int((j+1)<<16)|i);
                }
                FT_Done_MM_Var(lib,axes);
            }
            FT_Done_Face(f);
        }
    };
    if(getenv("FONT_PATH"))add(getenv("FONT_PATH"));
    if(getenv("EXTRA_FONTS"))for(auto &p:fontFiles(getenv("EXTRA_FONTS")))add(p);
    if(getenv("SYSTEM_FACES")){
        // On a Mac without fontconfig, try the installed system fonts directly.
        if(!*getenv("SYSTEM_FACES"))
            for(auto &p:fontFiles("/System/Library/Fonts"))add(p);
        istringstream rows(getenv("SYSTEM_FACES"));
        string row;
        while(getline(rows,row)){
            auto pos=row.rfind('\t');
            if(pos!=string::npos)choices.emplace(row.substr(0,pos),number(row.substr(pos+1),0,INT_MAX));
        }
    }
    struct Result {double mae;string name,path;int px,bold,index,gamma;};
    vector<Result> results;
    for(auto &[path,index]:choices)try{
        Faces family;
        family.open(lib,path,index);
        if((family.label+path).find_first_of("\t\r\n")!=string::npos)continue;
        vector<FT_Face> faces;
        for(auto c:line)faces.push_back(family.find(c));
        if(find(faces.begin(),faces.end(),nullptr)!=faces.end())continue;
        Result best{1e9,family.label,path,0,0,index,0};
        for(int px=max(8,center-2);px<=min(256,center+2);px++){
            family.resize(px);
            for(int bold:{0,24})for(int gamma:{100,131}){
                auto gray=shades(ink,paper,gamma);
                long long sum=0;
                for(size_t i=0;i<line.size()&&sum<best.mae*values.size();i++){
                    auto glyph=raster(faces[i],line[i],bold,gray);
                    sum+=fitCell(glyph,samples[i].data(),starts[i+1]-starts[i],top-y,bottom-y).sum;
                }
                double mae=double(sum)/values.size();
                if(mae<best.mae)best={mae,family.label,path,px,bold,index,gamma};
            }
        }
        results.push_back(best);
    }catch(const runtime_error &e){cerr<<"skip "<<path<<" ("<<e.what()<<")\n";}
    require(!results.empty(),"no usable face covers calibration text");
    stable_sort(results.begin(),results.end(),[](auto &a,auto &b){return a.mae<b.mae;});
    for(auto &r:results)printf("%.3f\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n",
        r.mae,r.name.c_str(),r.px,r.bold,r.index,ink,paper,r.gamma,r.path.c_str());
    return 0;
}
