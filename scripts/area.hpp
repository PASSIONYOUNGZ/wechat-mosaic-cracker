#pragma once

// A resized grid may alternate between two integer widths. Persistent weak
// edges give a period estimate, not evidence for a particular blur algorithm.
bool fractionalGrid(const Image &im,int x,int y,int w,int h){
    vector<int> cols(w),rows(h),xs,ys;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int val=im.at(x+i,y+j);
        if(i&&abs(val-im.at(x+i-1,y+j))>=5)cols[i]++;
        if(j&&abs(val-im.at(x+i,y+j-1))>=5)rows[j]++;
    }
    for(int i=1;i<w;i++)if(cols[i]>=max(5,h/6))xs.push_back(i+x);
    int rowMin=max({5,w/6,*max_element(rows.begin(),rows.end())/2});
    for(int j=1;j<h;j++)if(rows[j]>=rowMin)ys.push_back(j+y);
    if(min(xs.size(),ys.size())<2||max(xs.size(),ys.size())<4)return false;
    auto phase=[](const vector<int>& edges,double p){
        double s=0,c=0,k=2*acos(-1.)/p;
        for(int pos:edges){s+=sin(pos*k);c+=cos(pos*k);}
        double a=atan2(s,c)/k;
        return pair<double,double>{hypot(s,c)/edges.size(),a+p*round((edges[0]-a)/p)};
    };
    double best=0,period=0,ax=0,ay=0;
    double cap=min({128.,double(xs.back()-xs.front()+1),double(ys.back()-ys.front()+1)});
    for(double p=4;p<=cap;p+=.0625){
        auto [cx,a]=phase(xs,p);auto [cy,b]=phase(ys,p);
        if(min(cx,cy)>.88&&cx+cy>best){
            best=cx+cy;period=p;ax=a;ay=b;
        }
    }
    if(!period)return false;
    printf("PERIOD=%.4f AX=%.3f AY=%.3f  approximate-grid edges=%zu,%zu\n",period,ax,ay,xs.size(),ys.size());
    return true;
}
double gridParam(const char *key,double def,double lo,double hi){
    if(!getenv(key))return def;
    string value=getenv(key);
    size_t n=0;double a=stod(value,&n);
    require(n==value.size()&&a>=lo&&a<=hi,string("bad ")+key);
    return a;
}
vector<int> gridBounds(int from,int to,double anchor,double period){
    int k=floor((from-anchor)/period);
    vector<int> edges;
    do{
        int edge=lround(anchor+(k++)*period);
        if(edge>from&&edges.empty())throw runtime_error("grid origin");
        if(edge==from)edges.clear();
        edges.push_back(edge);
    }while(edges.back()<to);
    return edges;
}
template<class Render>
int areaScan(const Image &im,const vector<int> &starts,int y,int top,int bottom,int paper,
             int step,int gx,int gy,int limit,const wstring &alphabet,const vector<wstring> &lines,Render render){
    double period=gridParam("PERIOD",step,2,128);
    auto xs=gridBounds(starts.front(),starts.back(),gridParam("AX",gx,-128,im.w),period);
    auto ys=gridBounds(top,bottom+1,gridParam("AY",gy,-128,im.h),period);
    int nx=xs.size()-1,ny=ys.size()-1;
    vector<double> observed(nx*ny);
    vector<vector<double>> predicted(lines.size(),vector<double>(nx*ny));
    bool contrast=false;
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        int u=clamp((xs[i]+xs[i+1])/2,0,im.w-1);
        int v=clamp((ys[j]+ys[j+1])/2,top,bottom);
        // At a partially painted top edge, sample farther inside the mask.
        if(!j)v=max(v,min(top+4,ys[j+1]-1));
        double a=paper-im.at(u,v);
        observed[j*nx+i]=a;
        contrast|=abs(a)>=4;
    }
    require(contrast,"no contrasting blocks");
    for(size_t pos=0;pos+1<starts.size();pos++){
        int left=starts[pos],right=starts[pos+1];
        struct Part{int bin,l,r,t,b;double scale,weight;};
        vector<Part> parts;
        for(int i=0;i<nx;i++){
            int l=max(left,xs[i]),r=min(right,xs[i+1]);
            if(r<=l)continue;
            int width=xs[i+1]-xs[i];
            double weight=double(r-l)/(min(xs[i+1],starts.back())-max(xs[i],starts.front()));
            for(int j=0;j<ny;j++)parts.push_back({j*nx+i,l,r,max(top,ys[j]),min(bottom+1,ys[j+1]),
                1./(width*(ys[j+1]-ys[j])),weight});
        }
        wstring options=lines.empty()?alphabet:L"";
        for(auto &line:lines)if(options.find(line[pos])==wstring::npos)options+=line[pos];
        vector<pair<double,wchar_t>> order;
        for(auto c:options){
            auto glyph=render(c);
            double score=0;
            for(auto &part:parts){
                int sum=0;
                for(int v=part.t;v<part.b;v++)for(int u=part.l;u<part.r;u++)
                    sum+=paper-glyph(u-left,v-y);
                double a=sum*part.scale,b=observed[part.bin];
                // A shared block only weakly constrains either individual glyph.
                double excess=max(0.,abs(a)-abs(b)),d=(a-part.weight*b)*part.weight;
                score+=excess*excess+d*d;
                for(size_t k=0;k<lines.size();k++)if(lines[k][pos]==c)predicted[k][part.bin]+=a;
            }
            order.emplace_back(score,c);
        }
        if(lines.empty()){
            sort(order.begin(),order.end());
            printf("%02zu x=%d ",pos+1,left);
            for(int i=0;i<min(limit,int(order.size()));i++)printf("%lc=%.1f ",order[i].second,order[i].first);
            puts("");
        }
    }
    for(size_t k=0;k<lines.size();k++){
        double sq=0;
        for(size_t i=0;i<observed.size();i++){
            double d=predicted[k][i]-observed[i];sq+=d*d;
        }
        printf("[%ls] blocks=%zu RMSE=%.3f\n",lines[k].c_str(),observed.size(),sqrt(sq/observed.size()));
    }
    return 0;
}
