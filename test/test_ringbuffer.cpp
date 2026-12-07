#include <iostream>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include "serial_frame_pipeline/ring_buffer.hpp"
namespace {
    struct State{
        std::size_t size;
        bool empty;
        bool full;
        std::size_t capacity;
        std::size_t overflowCounter;
    };

    bool checkState(const State& sols, const sfp::RingBuffer<std::uint8_t,4>& rb){
    int errorCounter = 0;
    // return rb.empty() && (rb.size()==0) && !rb.full() && (rb.capacity()==4) && (rb.overflowCount()==0);
    if (rb.size()!=sols.size){
        std::cout<<"Buffer size is not "<<sols.size<<"\n";
        errorCounter++;
    }
    if (rb.empty()!=sols.empty){
        std::cout<<"Buffer empty is not "<<sols.empty<<"\n";
        errorCounter++;
    }
    if (rb.full()!=sols.full){
        std::cout<<"Buffer full is not "<<sols.full<<"\n";
        errorCounter++;
    }
    if (rb.capacity()!=sols.capacity){
        std::cout<<"Buffer capacity is not "<<sols.capacity<<"\n";
        errorCounter++;
    }
    if (rb.overflowCount()!=sols.overflowCounter){
        std::cout<<"Buffer overflow counter is not "<<sols.overflowCounter<<"\n";
        errorCounter++;
    }
    return errorCounter == 0;
}
bool testEmpty(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    State sols = {.size=0,.empty=true,.full=false,.capacity=4,.overflowCounter=0};
    return checkState(sols,rb);
    
}
bool testFull(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    bool output = true;
    for(std::size_t i = 0; i < 4; i++){
        if (!rb.push(static_cast<std::uint8_t>(0))) {
            output = false;
            std::cout<<"Push returned false before being full\n";
        }
    }
    State sols = {.size=4,.empty=false,.full=true,.capacity=4,.overflowCounter=0};
    return (output && checkState(sols,rb));
}
bool testPushFull(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    bool output = true;
    for(std::size_t i = 0; i < 4; i++){
        if (!rb.push(static_cast<std::uint8_t>(0))) {
            output = false;
            std::cout<<"Push returned false before being full\n";
        }
    }
    if(rb.push(static_cast<std::uint8_t>(0))){
        output = false;
        std::cout<<"Push returned true after being full\n";
    
    }
    State sols = {.size=4,.empty=false,.full=true,.capacity=4,.overflowCounter=1};
    return (output && checkState(sols,rb));

}
bool testPopEmpty(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    bool output = true;
    if(rb.pop()!=std::nullopt){
        std::cout<<"Pop did not return std::nullopt with the buffer empty\n";
        output = false;
    }
    State sols = {.size=0,.empty=true,.full=false,.capacity=4,.overflowCounter=0};
    return (output && checkState(sols,rb));
}
bool testFIFO(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    bool output = true;
    std::array<std::uint8_t,3> inputs = {1,2,3};
    for(auto& input : inputs) {
        if(!rb.push(input)){
            output = false;
            std::cout<<"Push returned false before being full\n";
        }
    }
    for(auto& input : inputs) {
        if(rb.pop()!=input){
            output = false;
            std::cout<<"Pop did not return the correct element "<<static_cast<int>(input)<<"\n";
        }
    }
    State sols = {.size=0,.empty=true,.full=false,.capacity=4,.overflowCounter=0};
    return (output && checkState(sols,rb));
}

bool testWraparound(){
    sfp::RingBuffer<std::uint8_t,4> rb;
    bool output = true;
    std::array<std::uint8_t,4> inputs_1 = {1,2,3,4};
    std::array<std::uint8_t,2> inputs_2 = {5,6};
    std::array<std::uint8_t,4> outputs = {3,4,5,6};
    for(auto& input : inputs_1) {
        if(!rb.push(input)){
            output = false;
            std::cout<<"Push returned false before being full\n";
        }
    }
    if(rb.pop()!=1){
        std::cout<<"First pop did not get 1\n";
        output = false;
    }
    if(rb.pop()!=2){
        std::cout<<"Second pop did not get 2\n";
        output = false;
    }
    for(auto& input : inputs_2) {
        if(!rb.push(input)){
            output = false;
            std::cout<<"Push returned false before being full\n";
        }
    }
    for(auto& out : outputs) {
        if(rb.pop()!=out){
            output = false;
            std::cout<<"Pop did not return the correct element "<<static_cast<int>(out)<<"\n";
        }
    }
    State sols = {.size=0,.empty=true,.full=false,.capacity=4,.overflowCounter=0};
    return (output && checkState(sols,rb));
}
}

int main(){
    std::array<std::pair<std::string, bool (*)()>,6> checks{{
      {"Empty on creation",testEmpty},
      {"Full after 4 pushes",testFull},
      {"Push after full", testPushFull},
      {"Pop with empty buffer", testPopEmpty},
      {"FIFO order", testFIFO},
      {"Wraparound", testWraparound}
    }};
    int errorCounter = 0;
    for (const auto& x : checks){
      if(!x.second()){
        std::cout<<x.first<<" test failed\n";
        errorCounter++;
      }
    }
    return errorCounter == 0 ? 0 : 1;
}