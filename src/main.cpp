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
    std::cerr << command << ": command not found" << std::endl;
    cout<<"$ ";
  }
}