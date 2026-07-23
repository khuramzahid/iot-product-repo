# Objective

Create the **first working prototype** of an ESP8266-based IoT device using the **ESP-12E (NodeMCU)** board.

The ESP8266 should operate as a **Wi-Fi Access Point**, host a simple web page, and allow the user to toggle the onboard LED from any device connected to the ESP's Wi-Fi network.

---

# Requirements

## Hardware

* Board: ESP-12E / NodeMCU ESP8266
* Framework: Arduino
* Language: C++
* Use the Arduino IDE compatible libraries.

---

## Wi-Fi Access Point

The ESP8266 should:

* Create its own Wi-Fi Access Point.
* SSID: `ESP8266_LED`
* Password: `12345678`
* Print the assigned AP IP address on the Serial Monitor.

---

## Web Server

Implement an HTTP server running on port 80.

When a browser visits the ESP's IP address:

* Serve a clean HTML page directly from program memory (`PROGMEM`).
* No external CSS or JavaScript libraries.
* Everything should be self-contained.

---

## HTML UI

The page should display:

* Title:

  ```
  ESP8266 LED Controller
  ```

* Current LED status:

  * ON
  * OFF

* Two large buttons:

  * Turn ON
  * Turn OFF

Use modern HTML/CSS styling:

* Centered content
* Rounded buttons
* Mobile-friendly
* Responsive layout
* Pleasant colors
* No frameworks

---

## LED Control

The buttons should send HTTP requests to:

```
/on
```

and

```
/off
```

The ESP should:

* Toggle the onboard LED.
* Update the stored LED state.
* Redirect back to the main page.

Remember:

The NodeMCU onboard LED is **active LOW**.

Meaning:

* LOW = LED ON
* HIGH = LED OFF

The LED should start in the OFF state.

---

## Code Structure

Organize the sketch into logical functions such as:

* setupWiFiAP()
* setupWebServer()
* handleRoot()
* handleLEDOn()
* handleLEDOff()

Keep the code clean and easy to understand because it will be used for teaching beginners.

---

## Serial Output

Print useful debugging information:

* AP started
* SSID
* Password
* IP Address
* Client requests (optional)

---

## Deliverables

Provide:

1. Complete Arduino sketch
2. Explanation of each major section
3. Wiring information (if any)
4. Expected Serial Monitor output
5. Instructions for testing from a phone or laptop

---

## Constraints

* Do not use asynchronous web server libraries.
* Use the standard ESP8266WebServer library.
* Keep the implementation simple and beginner-friendly.
* Add comments throughout the code explaining what each section does.
* Ensure the code compiles without modification for an ESP-12E / NodeMCU board.
