#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <wincodec.h>
#include <objidl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#include <iostream>
#include <algorithm>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace {
constexpr unsigned short kPort = 8765;
constexpr int kJpegQuality = 72;
using Bytes = std::vector<unsigned char>;

std::string receiverPage() {
  return R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"><meta name="theme-color" content="#090b10"><title>AirDesk Receiver</title><style>
*{box-sizing:border-box}body{margin:0;background:#090b10;color:#f4f6fb;font:14px system-ui;min-height:100vh;display:flex;flex-direction:column}.bar{height:56px;padding:0 18px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid #252c39}.brand{font-weight:800;letter-spacing:-.5px}.brand b{color:#a7f36b}.state{font-size:11px;color:#a7f36b}.stage{flex:1;display:grid;place-items:center;padding:12px;min-height:0}.screen{max-width:100%;max-height:calc(100vh - 100px);object-fit:contain;touch-action:none;border:1px solid #303846;border-radius:8px;background:#111720;box-shadow:0 20px 70px #0008}.bottom{padding:10px 18px;color:#8f9aaa;font-size:11px;display:flex;justify-content:space-between}.empty{color:#8993a2;text-align:center;line-height:1.7}
</style></head><body><header class="bar"><div class="brand">Air<b>Desk</b></div><div class="state" id="state">● CONNECTED TO HOST</div></header><main class="stage"><img class="screen" id="screen" alt="Windows desktop stream"><div class="empty" id="empty">Waiting for the first frame…</div></main><footer class="bottom"><span>Local network · Prototype stream</span><span id="resolution">Screen capture</span></footer><script>
const img=document.getElementById('screen'),empty=document.getElementById('empty'),state=document.getElementById('state');let loaded=false;
function frame(){img.src='/screen.jpg?t='+Date.now()}img.onload=()=>{loaded=true;img.style.display='block';empty.style.display='none';state.textContent='● LIVE · LOCAL'};img.onerror=()=>{state.textContent='● RECONNECTING';setTimeout(frame,700)};img.style.display='none';frame();setInterval(()=>{if(loaded)frame()},120);
let last=0;function send(kind,x,y){const now=Date.now();if(kind==='move'&&now-last<35)return;last=now;const r=img.getBoundingClientRect();const nx=Math.max(0,Math.min(1,(x-r.left)/r.width)),ny=Math.max(0,Math.min(1,(y-r.top)/r.height));fetch('/input',{method:'POST',headers:{'Content-Type':'text/plain'},body:kind+' '+nx+' '+ny}).catch(()=>{})}
img.addEventListener('pointermove',e=>send('move',e.clientX,e.clientY));img.addEventListener('pointerdown',e=>{img.setPointerCapture(e.pointerId);send('click',e.clientX,e.clientY)});img.addEventListener('contextmenu',e=>e.preventDefault());
</script></body></html>)HTML";
}

bool sendAll(SOCKET s, const char* data, size_t size) {
  while (size) { int n = send(s, data, static_cast<int>(std::min<size_t>(size, 1<<20)), 0); if (n <= 0) return false; data += n; size -= static_cast<size_t>(n); }
  return true;
}
void response(SOCKET s, const char* status, const char* type, const Bytes& body) {
  std::ostringstream h; h << "HTTP/1.1 " << status << "\r\nContent-Type: " << type << "\r\nContent-Length: " << body.size() << "\r\nCache-Control: no-store\r\nConnection: close\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\n\r\n";
  const auto head=h.str(); sendAll(s,head.data(),head.size()); if(!body.empty()) sendAll(s,reinterpret_cast<const char*>(body.data()),body.size());
}
void textResponse(SOCKET s,const char* status,const char* type,const std::string& body){Bytes b(body.begin(),body.end());response(s,status,type,b);}

bool captureJpeg(Bytes& output) {
  const int width=GetSystemMetrics(SM_CXSCREEN), height=GetSystemMetrics(SM_CYSCREEN);
  if(width<=0||height<=0)return false;
  HDC screen=GetDC(nullptr); HDC memory=CreateCompatibleDC(screen); HBITMAP bitmap=CreateCompatibleBitmap(screen,width,height);
  if(!screen||!memory||!bitmap){if(bitmap)DeleteObject(bitmap);if(memory)DeleteDC(memory);if(screen)ReleaseDC(nullptr,screen);return false;}
  HGDIOBJ old=SelectObject(memory,bitmap); const BOOL copied=BitBlt(memory,0,0,width,height,screen,0,0,SRCCOPY|CAPTUREBLT);
  SelectObject(memory,old); DeleteDC(memory); ReleaseDC(nullptr,screen);
  if(!copied){DeleteObject(bitmap);return false;}
  IWICImagingFactory* factory=nullptr; IWICBitmap* wicBitmap=nullptr; IWICStream* stream=nullptr; IWICBitmapEncoder* encoder=nullptr; IWICBitmapFrameEncode* frame=nullptr; IPropertyBag2* props=nullptr;
  HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
  if(SUCCEEDED(hr))hr=factory->CreateBitmapFromHBITMAP(bitmap,nullptr,WICBitmapUseAlpha,&wicBitmap);
  if(SUCCEEDED(hr))hr=factory->CreateStream(&stream);
  if(SUCCEEDED(hr))hr=stream->InitializeFromMemory(nullptr,0);
  // A growable HGLOBAL stream is used because frame size is not known in advance.
  IStream* memStream=nullptr; HGLOBAL global=GlobalAlloc(GMEM_MOVEABLE,0);
  if(SUCCEEDED(hr)){if(global)hr=CreateStreamOnHGlobal(global,TRUE,&memStream);else hr=E_OUTOFMEMORY;}
  if(SUCCEEDED(hr))hr=factory->CreateEncoder(GUID_ContainerFormatJpeg,nullptr,&encoder);
  if(SUCCEEDED(hr))hr=encoder->Initialize(memStream,WICBitmapEncoderNoCache);
  if(SUCCEEDED(hr))hr=encoder->CreateNewFrame(&frame,&props);
  if(SUCCEEDED(hr))hr=frame->Initialize(props);
  if(SUCCEEDED(hr))hr=frame->SetSize(width,height);
  WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
  if(SUCCEEDED(hr))hr=frame->SetPixelFormat(&format);
  if(SUCCEEDED(hr))hr=frame->WriteSource(wicBitmap,nullptr);
  if(SUCCEEDED(hr))hr=frame->Commit();
  if(SUCCEEDED(hr))hr=encoder->Commit();
  if(SUCCEEDED(hr)){
    STATSTG stat{}; if(SUCCEEDED(memStream->Stat(&stat,STATFLAG_NONAME))&&stat.cbSize.QuadPart>0){
      LARGE_INTEGER zero{}; memStream->Seek(zero,STREAM_SEEK_SET,nullptr);
      output.resize(static_cast<size_t>(stat.cbSize.QuadPart)); ULONG read=0;
      hr=memStream->Read(output.data(),static_cast<ULONG>(output.size()),&read);
      if(FAILED(hr)||read!=output.size())output.clear();
    }
  }
  if(props)props->Release();if(frame)frame->Release();if(encoder)encoder->Release();if(memStream)memStream->Release();if(stream)stream->Release();if(wicBitmap)wicBitmap->Release();if(factory)factory->Release();DeleteObject(bitmap);
  return !output.empty();
}
void handleInput(const std::string& body) {
  std::istringstream in(body);std::string action;double x=0,y=0;in>>action>>x>>y;
  if(action=="move"||action=="click"){
    x=std::clamp(x,0.0,1.0);y=std::clamp(y,0.0,1.0);
    const int sx=static_cast<int>(x*(GetSystemMetrics(SM_CXSCREEN)-1));const int sy=static_cast<int>(y*(GetSystemMetrics(SM_CYSCREEN)-1));
    SetCursorPos(sx,sy);
    if(action=="click"){INPUT event{};event.type=INPUT_MOUSE;event.mi.dwFlags=MOUSEEVENTF_LEFTDOWN;SendInput(1,&event,sizeof(event));event.mi.dwFlags=MOUSEEVENTF_LEFTUP;SendInput(1,&event,sizeof(event));}
  }
}
std::string localAddress(){
  char host[256]{};if(gethostname(host,sizeof(host))!=0)return "127.0.0.1";
  addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo* result=nullptr;
  if(getaddrinfo(host,nullptr,&hints,&result)!=0)return "127.0.0.1";
  std::string found="127.0.0.1";
  for(auto p=result;p;p=p->ai_next){auto* a=reinterpret_cast<sockaddr_in*>(p->ai_addr);char ip[INET_ADDRSTRLEN]{};inet_ntop(AF_INET,&a->sin_addr,ip,sizeof(ip));if(std::string(ip).rfind("127.",0)!=0){found=ip;break;}}
  freeaddrinfo(result);return found;
}
void serve(SOCKET client){
  std::string request;char buffer[8192];int n=0;
  while((n=recv(client,buffer,sizeof(buffer),0))>0){request.append(buffer,n);if(request.find("\r\n\r\n")!=std::string::npos)break;if(request.size()>65536)break;}
  if(request.empty()){closesocket(client);return;}
  const auto lineEnd=request.find("\r\n");const std::string line=request.substr(0,lineEnd);std::istringstream first(line);std::string method,path;first>>method>>path;
  const auto headerEnd=request.find("\r\n\r\n");std::string body=headerEnd==std::string::npos?"":request.substr(headerEnd+4);
  size_t contentLength=0;auto pos=request.find("Content-Length:");if(pos!=std::string::npos)contentLength=static_cast<size_t>(std::strtoul(request.c_str()+pos+15,nullptr,10));
  while(body.size()<contentLength){n=recv(client,buffer,sizeof(buffer),0);if(n<=0)break;body.append(buffer,n);}
  if(method=="OPTIONS"){textResponse(client,"204 No Content","text/plain","");}
  else if(method=="GET"&&path=="/"){textResponse(client,"200 OK","text/html; charset=utf-8",receiverPage());}
  else if(method=="GET"&&path=="/status"){textResponse(client,"200 OK","application/json","{\"name\":\"AirDesk Host\",\"status\":\"ready\",\"capture\":\"gdi-wic\",\"port\":8765}");}
  else if(method=="GET"&&path.rfind("/screen.jpg",0)==0){Bytes jpg;if(captureJpeg(jpg))response(client,"200 OK","image/jpeg",jpg);else textResponse(client,"500 Internal Server Error","text/plain","Screen capture failed");}
  else if(method=="POST"&&path=="/input"){handleInput(body);textResponse(client,"200 OK","application/json","{\"ok\":true}");}
  else textResponse(client,"404 Not Found","text/plain","Not found");
  shutdown(client,SD_SEND);closesocket(client);
}
}
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int){
  SetProcessDPIAware();
  HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
  WSADATA wsa{};if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){MessageBoxW(nullptr,L"Could not initialize Winsock.",L"AirDesk Host",MB_ICONERROR);if(SUCCEEDED(com))CoUninitialize();return 1;}
  SOCKET server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(server==INVALID_SOCKET){MessageBoxW(nullptr,L"Could not create local server socket.",L"AirDesk Host",MB_ICONERROR);WSACleanup();if(SUCCEEDED(com))CoUninitialize();return 1;}
  BOOL reuse=TRUE;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&reuse),sizeof(reuse));
  sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(kPort);address.sin_addr.s_addr=htonl(INADDR_ANY);
  if(bind(server,reinterpret_cast<sockaddr*>(&address),sizeof(address))==SOCKET_ERROR||listen(server,8)==SOCKET_ERROR){MessageBoxW(nullptr,L"Port 8765 is unavailable. Close another AirDesk Host instance or change the port.",L"AirDesk Host",MB_ICONERROR);closesocket(server);WSACleanup();if(SUCCEEDED(com))CoUninitialize();return 1;}
  const std::string url="http://"+localAddress()+":"+std::to_string(kPort)+"/";
  std::cout<<"AirDesk Host is running.\nOpen on this PC or another device on the same Wi-Fi:\n"<<url<<"\n\nPrototype: local JPEG polling + mouse input. Do not expose this port to the internet.\n";
  MessageBoxA(nullptr,("AirDesk Host is running.\n\nOpen this address on your tablet or phone (same Wi-Fi):\n"+url+"\n\nKeep this window open while connected.").c_str(),"AirDesk Host",MB_ICONINFORMATION);
  while(true){SOCKET client=accept(server,nullptr,nullptr);if(client==INVALID_SOCKET)break;serve(client);}
  closesocket(server);WSACleanup();if(SUCCEEDED(com))CoUninitialize();return 0;
}