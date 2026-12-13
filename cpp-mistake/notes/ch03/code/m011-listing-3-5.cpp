#include <iostream>
#include <vector>
int main(){std::vector<int> values; for(int i=0;i<10;++i) values.push_back(i*2);
 for (auto i = values.size() - 1; i >= 0; --i) std::cout << values[i] << "\n"; }
