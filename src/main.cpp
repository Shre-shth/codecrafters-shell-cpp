#include <iostream>
#include <string>

using namespace std;
int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  std::cout << "$ ";

  while(true){
    std::string command;
    std::cin >> command;
    if(command=="exit"){
      break;
    }
    else if(command.substr(0,4)=="echo"){
      cout<<command.substr(5)<<endl;
    }
    else
      cout << command << ": command not found" << endl;
    cout<<"$ ";
  }
}