#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Codes = std::map<unsigned char, std::string>;
static void shannonBuild(const std::vector<std::pair<unsigned char, std::size_t>>& a, std::size_t lo, std::size_t hi, std::string p, Codes& out) {
    if (lo == hi) { out[a[lo].first] = p.empty() ? "0" : p; return; }
    std::size_t total=0; for(std::size_t i=lo;i<=hi;++i) total+=a[i].second;
    std::size_t sum=0, split=lo; for(std::size_t k=lo;k<hi;++k){sum+=a[k].second; split=k; if(sum*2>=total) break;}
    shannonBuild(a,lo,split,p+"0",out); shannonBuild(a,split+1,hi,p+"1",out);
}
static Codes shannon(const std::string& s) {
    std::map<unsigned char,std::size_t> freq; for(unsigned char c:s) ++freq[c];
    std::vector<std::pair<unsigned char,std::size_t>> a(freq.begin(),freq.end());
    std::sort(a.begin(),a.end(),[](auto x,auto y){ return x.second!=y.second ? x.second>y.second : x.first<y.first; });
    Codes out; if(!a.empty()) shannonBuild(a,0,a.size()-1,"",out); return out;
}
struct Node { std::size_t f; int left=-1,right=-1; unsigned char ch=0; bool leaf=false; };
static Codes huffman(const std::string& s) {
    std::map<unsigned char,std::size_t> f; for(unsigned char c:s) ++f[c];
    std::vector<Node> nodes; using Q=std::pair<std::size_t,int>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;
    for(auto [c,n]:f){nodes.push_back({n,-1,-1,c,true});q.push({n,(int)nodes.size()-1});}
    if(nodes.empty()) return {};
    while(q.size()>1){auto x=q.top();q.pop();auto y=q.top();q.pop();nodes.push_back({x.first+y.first,x.second,y.second,0,false});q.push({nodes.back().f,(int)nodes.size()-1});}
    Codes out; auto walk=[&](auto&& self,int i,std::string p)->void {if(nodes[i].leaf){out[nodes[i].ch]=p.empty()?"0":p;return;}self(self,nodes[i].left,p+"0");self(self,nodes[i].right,p+"1");}; walk(walk,q.top().second,""); return out;
}
static std::string encode(const std::string& s,const Codes& c){std::string b;for(unsigned char ch:s)b+=c.at(ch);return b;}
static std::string decode(const std::string& b,const Codes& c){std::map<std::string,unsigned char> rev;for(auto [ch,code]:c)rev[code]=ch;std::string out,cur;for(char bit:b){if(bit!='0'&&bit!='1')throw std::runtime_error("Код содержит символ, отличный от 0/1");cur+=bit;auto i=rev.find(cur);if(i!=rev.end()){out+=(char)i->second;cur.clear();}}if(!cur.empty())throw std::runtime_error("Некорректный хвост битовой строки");return out;}
static std::string readFile(const std::string& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Не удалось открыть файл: "+p);std::ostringstream s;s<<f.rdbuf();return s.str();}
static void show(const char* name,const std::string& s,const Codes& c){auto bits=encode(s,c);auto restored=decode(bits,c);std::cout<<name<<": символов="<<s.size()<<", исходно="<<s.size()*8<<" бит, код="<<bits.size()<<" бит, сжатие="<<(s.empty()?0.0:100.0*(1.0-(double)bits.size()/(s.size()*8)))<<"%, round-trip="<<(restored==s?"OK":"FAIL")<<"\n";}
int main(int argc,char**argv){try{
 if(argc>=3 && std::string(argv[1])=="--file"){auto s=readFile(argv[2]);auto sf=shannon(s),hf=huffman(s);show("Шеннон—Фано",s,sf);show("Хаффман",s,hf);return 0;}
 if(argc>=3 && std::string(argv[1])=="--huffman-name"){std::string s=argv[2];auto c=huffman(s);std::cout<<"Символ | Частота | Вероятность | Код\n";std::map<unsigned char,int> f;for(unsigned char x:s)++f[x];for(auto [ch,n]:f)std::cout<<(ch==' '?std::string("␠"):std::string(1,(char)ch))<<" | "<<n<<" | "<<(double)n/s.size()<<" | "<<c[ch]<<"\n";std::cout<<"Битовая строка: "<<encode(s,c)<<"\n";show("Хаффман",s,c);return 0;}
 std::string s=argc>1?argv[1]:"Эне-бене, рики-таки, Буль-буль-буль, Караки-шмаки Эус-деус-краснодеус бац";auto c=shannon(s);std::cout<<"Символ | Код\n";for(auto [ch,code]:c)std::cout<<(ch==' '?std::string("␠"):std::string(1,(char)ch))<<" | "<<code<<"\n";std::cout<<"Кодированная строка: "<<encode(s,c)<<"\n";show("Шеннон—Фано",s,c);show("Хаффман",s,huffman(s));
 }catch(const std::exception&e){std::cerr<<"Ошибка: "<<e.what()<<"\n";return 1;} }
