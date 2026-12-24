# ESP32H2 ir remote for Samsung TV 📺📱 

In this project i realize a Zigbee ir remote device for Samsung TV to insert into my Home Assitant ecosystem.

## Schema
<picture>
  <img src="/images/esp-ir-remote-schema.PNG" alt="build_conf" style="width:auto;">
</picture>

## Configuration
- To import IRremote lib into project, modify idf_component.yml adding:

  ```
  jorgecis/IRremoteIDF:
      version: "*"
      path: ${IDF_IRREMOTE_SDK}
  ```
  IDF_IRREMOTE_SDK is a .vscode variable pointing the directory of library.

- The library above is written in C++ so to use a g++ compiler convert:

  ir_remote.c -> ir_remote.cpp


## Results

[![CLick to view](https://img.youtube.com/vi/XXf0Fp-3mu8/maxresdefault.jpg)](https://www.youtube.com/watch?v=XXf0Fp-3mu8)

## Documentations
 - [IRremote8266 lib for ESP IDF](https://github.com/jorgecis/IRremoteIDF)
 - [Samsung TV ir sequences](https://github.com/lepiaf/IR-Remote-Code/tree/master)

### readme under construction... 🚧🛠️⏳🔄🔜