#include "rig.h"
#include <iostream>
int main(){
  for(auto& s:pet::Style::Builtins){

    std::cout<<"["<<s.id<<"]\n";
#define FIELD(x) std::cout<<#x<<"="<<s.x<<"\n"
    FIELD(emoji);FIELD(id);FIELD(name);FIELD(word);FIELD(fur);FIELD(fur2);FIELD(inner);FIELD(eye);FIELD(pupil);
    FIELD(outline);FIELD(accent);FIELD(accessoryColor);FIELD(pupilSize);FIELD(eyeSize);FIELD(outlineWidth);
    FIELD(chub);FIELD(head);FIELD(ears);FIELD(tail);FIELD(fluff);
    std::cout<<"animal="<<int(s.animal)<<"\npattern="<<int(s.pattern)<<"\naccessory="<<int(s.accessory)<<"\nnose="<<(s.nose?"true":"false")<<"\n";
  }
}
