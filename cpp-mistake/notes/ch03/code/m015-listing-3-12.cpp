#include <iostream>
#include <string>
#include <vector>
class Resource {
private:
    std::string name;
    int instance;
    static int handle;
public:
    Resource(const std::string& n) : name(n), instance(++handle) {}
    int id() const { return instance; }
};
int Resource::handle = 0;
int main() {
    std::vector<Resource> resources;
    resources.push_back(Resource("resource 1"));
    resources.push_back(Resource("resource 2"));
    for (int i = 0; i < resources.size(); ++i)
        std::cout << resources[i].id() << '\n';
    return 0;
}
