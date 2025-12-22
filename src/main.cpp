#include <iostream>
#include <string>

using namespace std;
int main() {
  // Flush after every std::cout / std:cerr

  while(true){
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    std::cout << "$ ";

    std::string cmd;
    std::getline(std::cin, cmd);
    if(cmd=="exit"){
      break;
    }
    else if(cmd.substr(0,4)=="echo"){
      cout<<cmd.substr(5)<<endl;
    }
    else if(cmd.substr(0,4)=="type"){
      if((cmd.substr(5)=="echo" || cmd.substr(5)=="exit" || cmd.substr(5)=="type")){
        cout<<cmd.substr(5)<<" is a shell builtin"<<endl;
      }
      else{
        cout<<cmd.substr(5)<<" : not found"<<endl;
      }
    }
    else{
      cout << cmd << ": command not found" << endl;
    }
  }
}