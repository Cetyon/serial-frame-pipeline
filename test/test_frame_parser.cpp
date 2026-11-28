#include "serial_frame_pipeline/checksum.hpp"
#include "serial_frame_pipeline/frame_parser.hpp"
#include <cstdint>
#include <array>
#include <iostream>
#include <vector>
#include <string>
#include <span>
#include <algorithm>
#include <optional>

namespace {
  std::string getStateName(sfp::FrameResult state){
    switch (state)
    {
      case sfp::FrameResult::Ready:
          return "Ready";
      case sfp::FrameResult::Incomplete:
          return "Incomplete";
      case sfp::FrameResult::BadChecksum:
          return "BadChecksum";
      case sfp::FrameResult::BadLen:
          return "BadLen";
      case sfp::FrameResult::Heartbeat:
          return "Heartbeat";
    }
    return "Unknown";
  }
  std::vector<std::uint8_t> makeFrame(std::span<const std::uint8_t> payload){
    std::uint8_t len = static_cast<std::uint8_t>(payload.size());
    std::vector<std::uint8_t> output;
    output.reserve(3 + payload.size());
    output.push_back(sfp::kFrameHeader);
    output.push_back(len);
    output.insert(output.end(), payload.begin(), payload.end());
    std::uint8_t checksum = sfp::computeChecksum(std::span{output}.subspan(2));
    output.push_back(checksum);
    return output;
  }
  std::vector<sfp::FrameResult> feedBytes(sfp::FrameParser& parser, std::span< const std::uint8_t> frame){
    std::vector<sfp::FrameResult> output;
    std::size_t n = frame.size();
    output.reserve(n);
    for(std::size_t i = 0; i < n; i++){
      sfp::FrameResult result = parser.feed(frame[i]);
      output.push_back(result);
    }
    return output;
  }
  bool checkReturn(const std::vector<sfp::FrameResult>& input, sfp::FrameResult finalResult){
    if (input.empty()){
      std::cout<<"FrameResult vector is empty\n";
      return false;
    }
    std::size_t n = input.size();
    for(std::size_t i = 0; i < n-1; i++){
      switch (input[i]){
        case sfp::FrameResult::Ready:
          std::cout<<"Early jump to Ready state at byte :"<<i<<"\n";
          return false;
        case sfp::FrameResult::Incomplete:
          break;
        case sfp::FrameResult::BadChecksum:
          std::cout<<"BadChecksum state after feeding byte "<<i<<"\n"; 
          return false;
        case sfp::FrameResult::BadLen:
          std::cout<<"BadLen state after feeding byte "<<i<<"\n"; 
          return false;
        case sfp::FrameResult::Heartbeat:
          std::cout<<"Heartbeat state after feeding byte "<<i<<"\n"; 
          return false;
      }
    }
    if ((input[n-1]!=finalResult)){
      std::cout<<"Last byte obtained "<<getStateName(input[n-1])<<" instead of " << getStateName(finalResult)<<"\n";
      return false;
    }
    return true;
  }
  bool checkFrame(const std::optional<sfp::Frame>& frame, std::span< const std::uint8_t> payload){
    if (frame == std::nullopt){
      std::cout<<"Received frame is empty\n";
      return false;
    }else if (frame->len != payload.size()){
      std::cout<<"Length mismatch frame->len: "<<static_cast<int>(frame->len)<<" and actual frame len: "<<static_cast<int>(payload.size())<<"\n";
      return false;
    }else if (!std::ranges::equal(payload,frame->getPayload())){
      std::cout<<"Payload mismatch\n";
      return false;
    }
    return true;
  }
  
}

bool testValidFrame(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 2> test1{0x10,0x20};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::Ready)) return false;
    if (!checkFrame(parser.takeFrame(),std::span{test1})) return false;
    return true;
}

bool testBadChecksum(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 2> test1{0x10,0x20};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    frame[frame.size()-1]++;
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if(!checkReturn(res,sfp::FrameResult::BadChecksum)) return false;
    std::optional<sfp::Frame> receivedFrame = parser.takeFrame();
    if (receivedFrame != std::nullopt){
      std::cout<<"Received frame isn't empty\n";
      return false;
    }
    return true;
}
bool testBadLen(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 2> test1{0x10,0x20};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    frame[1]=sfp::kMaxLen + 1;
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if(res[1] != sfp::FrameResult::BadLen){
      std::cout<<"Did not detect bad len\n"; 
      return false;
    }
    std::optional<sfp::Frame> receivedFrame = parser.takeFrame();
    if (receivedFrame != std::nullopt){
      std::cout<<"Received frame isn't empty\n";
      return false;
    }
    frame = makeFrame(test1);
    res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Parser did not recover after badlen: Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::Ready)) return false;
    if (!checkFrame(parser.takeFrame(),std::span{test1})) return false;
    return true;
}
bool testTwoFrames(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 2> test1{0x10,0x20};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::Ready)) return false;
    if (!checkFrame(parser.takeFrame(),std::span{test1})) return false;

    std::array<std::uint8_t, 3> test2{0x15,0x32,0x12};
    frame = makeFrame(test2);
    res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::Ready)) return false;
    if (!checkFrame(parser.takeFrame(),std::span{test2})) return false;
    return true;
}

bool testHeartbeat(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 0> test1{};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Heartbeat error: Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::Heartbeat)) return false;
    std::optional<sfp::Frame> receivedFrame = parser.takeFrame();

    if (receivedFrame != std::nullopt){
      std::cout<<"Heartbeat error: Received frame isn't empty\n";
      return false;
    }
    return true;
}

bool testSplitFrame(){
   sfp::FrameParser parser;
   std::array<std::uint8_t, 2> test1{0x10,0x20};
   std::vector<std::uint8_t> frame = makeFrame(test1);
   std::vector<sfp::FrameResult> res1 = feedBytes(parser,std::span{frame}.subspan(0,2));
   std::vector<sfp::FrameResult> res2 = feedBytes(parser,std::span{frame}.subspan(2));
   res1.insert(res1.end(),res2.begin(),res2.end());
   if (res1.size() != frame.size()){
      std::cout<<"Split test frame error: Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res1,sfp::FrameResult::Ready)) return false;
    if (!checkFrame(parser.takeFrame(),std::span{test1})) return false;
    return true;
}

bool testNoise(){
  sfp::FrameParser parser;
  std::array<std::uint8_t, 4> noise{0x13,0x25,0xAB,0x99};
  std::array<std::uint8_t, 2> test1{0x10,0x20};
  std::vector<std::uint8_t> frame = makeFrame(test1);
  std::vector<sfp::FrameResult> resNoise = feedBytes(parser,std::span{noise});
  if (!checkReturn(resNoise,sfp::FrameResult::Incomplete)){ 
    std::cout<<"Noise test error: Unexpected FrameResult obtained after feeding the noise\n";
    return false;
  }
  std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
  if (res.size() != frame.size()){
    std::cout<<"Noise test error: Less FrameResult obtained than bytes fed\n";
    return false;
  }
  if (!checkReturn(res,sfp::FrameResult::Ready)) return false;
  if (!checkFrame(parser.takeFrame(),std::span{test1})) return false;
  return true;
}

bool testHeartbeatChecksum(){
    sfp::FrameParser parser;
    std::array<std::uint8_t, 0> test1{};
    std::vector<std::uint8_t> frame = makeFrame(test1);
    frame.back()++;
    std::vector<sfp::FrameResult> res = feedBytes(parser,std::span{frame});
    if (res.size() != frame.size()){
      std::cout<<"Heartbeat with wrong checksum error: Less FrameResult obtained than bytes fed\n";
      return false;
    }
    if (!checkReturn(res,sfp::FrameResult::BadChecksum)) return false;
    std::optional<sfp::Frame> receivedFrame = parser.takeFrame();
    if (receivedFrame != std::nullopt){
      std::cout<<"Heartbeat with wrong checksum error: Received frame isn't empty\n";
      return false;
    }
    return true;
}
int main(){
    std::array<std::pair<std::string, bool (*)()>,8> checks{{
      {"ValidFrame",testValidFrame},
      {"Badchecksum",testBadChecksum},
      {"BadLen",testBadLen},
      {"Two consecutive frames",testTwoFrames},
      {"Heartbeat",testHeartbeat},
      {"Split Frame",testSplitFrame},
      {"Noise",testNoise},
      {"Heartbeat with wrong checksum", testHeartbeatChecksum}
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