# ST7796(S) SPI Driver
This is to be used as a component within your ESP32 project to interface with the LCD.
It works, however is still a work in progress since I am currently working on a new component that is meant solely for rendering.
## Reasoning
I wanted to keep this driver simple, so after initializing it correctly and exposing its CASET, RASET, and RAMWR functions, I believe it's best to have another component handle the rendering of a frame buffer. 
This is best since that component could then execute the same rendering functions for any other screen if it's given access to the LCD's CASET, RASET, and RAMWR functions. All that would be necessary to get a component like this working is to include the right driver.
