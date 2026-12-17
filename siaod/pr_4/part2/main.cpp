#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Result { int length; std::string subsequence; std::uint64_t states; };
static Result solve(const std::string& s) {
 const std::size_t n=s.size(); if(!n)return {0,"",0};
 std::vector<std::vector<int>> d(n,std::vector<int>(n));
 for(std::size_t i=0;i<n;++i)d[i][i]=1;
 for(std::size_t len=2;len<=n;++len)for(std::size_t i=0;i+len<=n;++i){std::size_t j=i+len-1;if(s[i]==s[j])d[i][j]=len==2?2:d[i+1][j-1]+2;else d[i][j]=std::max(d[i+1][j],d[i][j-1]);}
 std::string left,right;std::size_t i=0,j=n-1;
 while(i<j){if(s[i]==s[j]){left+=s[i];right+=s[j];++i;--j;}else if(d[i+1][j]>=d[i][j-1])++i;else --j;}
 if(i==j) left+=s[i];
 std::reverse(right.begin(),right.end());
 return {d[0][n-1],left+right,(std::uint64_t)n*(n+1)/2};
}
// Наивный эталон перебирает все 2^n подпоследовательностей.
static std::uint64_t brute(const std::string&s){const std::size_t n=s.size();std::uint64_t best=0,lim=std::uint64_t{1}<<n;for(std::uint64_t m=0;m<lim;++m){std::string t;for(std::size_t k=0;k<n;++k)if(m>>k&1)t+=s[k];if(std::equal(t.begin(),t.end(),t.rbegin()))best=std::max<std::uint64_t>(best,t.size());}return best;}
int main(int argc,char**argv){std::string s=argc>1?argv[1]:"BBABCBCAB";auto r=solve(s);std::cout<<"Исходная строка: "<<s<<"\nДлина наибольшей палиндромной подпоследовательности: "<<r.length<<"\nОдна из подпоследовательностей: "<<r.subsequence<<"\nСостояний ДП: "<<r.states<<"\nОценка перебора в лоб: 2^n = ";if(s.size()<63)std::cout<<(std::uint64_t{1}<<s.size());else std::cout<<">2^63";std::cout<<" кандидатов\n";if(s.size()<=20)std::cout<<"Проверка перебором: "<<(brute(s)==(std::uint64_t)r.length?"пройдена":"ОШИБКА")<<"\n";}
