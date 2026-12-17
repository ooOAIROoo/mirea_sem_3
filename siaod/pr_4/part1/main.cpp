#include <algorithm>
#include <cstdint>
#include <cstdio>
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
struct Lz77Token { std::size_t offset, length; unsigned char next; bool hasNext; };
static std::vector<Lz77Token> lz77Encode(const std::string& s,std::size_t window=8){
 std::vector<Lz77Token> out;std::size_t i=0;
 while(i<s.size()){std::size_t best=0,bestPos=0,start=i>window?i-window:0;
  for(std::size_t p=start;p<i;++p){std::size_t n=0;while(i+n<s.size()&&p+n<i&&s[p+n]==s[i+n])++n;if(n>best){best=n;bestPos=p;}}
  bool has= i+best<s.size();unsigned char next=has?(unsigned char)s[i+best]:0;
  out.push_back({best?i-bestPos:0,best,next,has});i+=best+(has?1:0);
 }
 return out;
}
static std::string lz77Decode(const std::vector<Lz77Token>& tokens){std::string out;for(auto t:tokens){if(t.offset==0&&t.length!=0)throw std::runtime_error("Некорректный LZ77 offset");for(std::size_t k=0;k<t.length;++k){if(t.offset>out.size())throw std::runtime_error("Некорректная LZ77-ссылка");out+=out[out.size()-t.offset];}if(t.hasNext)out+=(char)t.next;}return out;}
struct Lz78Token { std::size_t index; unsigned char next; bool hasNext; };
static std::vector<Lz78Token> lz78Encode(const std::string& s){
 std::map<std::string,std::size_t> dict;std::vector<Lz78Token> out;std::size_t pos=0,nextIndex=1;
 while(pos<s.size()){std::size_t best=0;std::string phrase;for(std::size_t j=pos;j<s.size();++j){phrase+=s[j];if(dict.count(phrase))best=j-pos+1;else break;}
  std::size_t after=pos+best;if(after<s.size()){out.push_back({best?dict.at(s.substr(pos,best)):0,(unsigned char)s[after],true});dict[s.substr(pos,after-pos+1)]=nextIndex++;pos=after+1;}
  else{if(best)out.push_back({dict.at(s.substr(pos,best)),0,false});else out.push_back({0,(unsigned char)s[pos],true});break;}
 }
 return out;
}
static std::string lz78Decode(const std::vector<Lz78Token>& tokens){std::vector<std::string> dict(1);std::string out;for(auto t:tokens){if(t.index>=dict.size())throw std::runtime_error("Некорректный индекс LZ78");std::string phrase=dict[t.index];if(t.hasNext)phrase+=(char)t.next;out+=phrase;if(t.hasNext)dict.push_back(phrase);}return out;}
static std::string showByte(unsigned char c){if(c==' ')return "<пробел>";if(c>=32&&c<127)return std::string(1,(char)c);char b[5];std::snprintf(b,sizeof b,"%02X",(unsigned)c);return std::string("\\x")+b;}
static void showLz77(const std::string&s){auto t=lz77Encode(s);std::cout<<"LZ77 (окно 8), токены (offset,length,next): ";for(auto x:t)std::cout<<"("<<x.offset<<","<<x.length<<","<<(x.hasNext?showByte(x.next):"EOF")<<") ";std::cout<<"\nВосстановление: "<<(lz77Decode(t)==s?"OK":"FAIL")<<"\n";}
static void showLz78(const std::string&s){auto t=lz78Encode(s);std::cout<<"LZ78, токены (index,next): ";for(auto x:t)std::cout<<"("<<x.index<<","<<(x.hasNext?showByte(x.next):"EOF")<<") ";std::cout<<"\nВосстановление: "<<(lz78Decode(t)==s?"OK":"FAIL")<<"\n";}
static void show(const char* name,const std::string& s,const Codes& c){auto bits=encode(s,c);auto restored=decode(bits,c);std::cout<<name<<": символов="<<s.size()<<", исходно="<<s.size()*8<<" бит, код="<<bits.size()<<" бит, сжатие="<<(s.empty()?0.0:100.0*(1.0-(double)bits.size()/(s.size()*8)))<<"%, round-trip="<<(restored==s?"OK":"FAIL")<<"\n";}
int main(int argc,char**argv){try{
 if(argc>=3 && std::string(argv[1])=="--file"){auto s=readFile(argv[2]);auto sf=shannon(s),hf=huffman(s);show("Шеннон—Фано",s,sf);show("Хаффман",s,hf);return 0;}
 if(argc>=3 && std::string(argv[1])=="--huffman-name"){std::string s=argv[2];auto c=huffman(s);std::cout<<"Байт UTF-8 | Частота | Вероятность | Код\n";std::map<unsigned char,int> f;for(unsigned char x:s)++f[x];for(auto [ch,n]:f)std::cout<<showByte(ch)<<" | "<<n<<" | "<<(double)n/s.size()<<" | "<<c[ch]<<"\n";std::cout<<"Битовая строка: "<<encode(s,c)<<"\n";show("Хаффман",s,c);return 0;}
 if(argc>=2 && std::string(argv[1])=="--variant-tasks"){showLz77("0100101010010000101");showLz78("лорлоралоранранлоран");return 0;}
 if(argc>=2 && std::string(argv[1])=="--self-test"){const std::string sample="Эне-бене, рики-таки, Буль-буль-буль, Караки-шмаки Эус-деус-краснодеус бац";for(const auto& codes:{shannon(sample),huffman(sample)})if(decode(encode(sample,codes),codes)!=sample)return 2;std::string b="0100101010010000101",z="лорлоралоранранлоран";if(lz77Decode(lz77Encode(b))!=b||lz78Decode(lz78Encode(z))!=z)return 3;std::cout<<"Все проверки пройдены\n";return 0;}

 std::string s=argc>1?argv[1]:"Эне-бене, рики-таки, Буль-буль-буль, Караки-шмаки Эус-деус-краснодеус бац";auto c=shannon(s);std::cout<<"Байт UTF-8 | Код Шеннона—Фано\n";for(auto [ch,code]:c)std::cout<<showByte(ch)<<" | "<<code<<"\n";std::cout<<"Кодированная строка: "<<encode(s,c)<<"\n";show("Шеннон—Фано",s,c);show("Хаффман",s,huffman(s));
 }catch(const std::exception&e){std::cerr<<"Ошибка: "<<e.what()<<"\n";return 1;} }
