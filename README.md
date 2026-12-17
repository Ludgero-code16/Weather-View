\# WeatherView



\## Project Overview



WeatherView is an interactive desktop weather application developed using C++ and openFrameworks for my second-year Computer Science CodeLab II assessment at Bath Spa University.



The application retrieves real-time weather information from WeatherAPI.com, allowing users to search for locations worldwide and view current weather conditions and a three-day forecast.



One of the main features is the dynamic animated background, which automatically changes depending on the current weather conditions and the local day or night status.



\## Features



\- Worldwide city search

\- Real-time weather information

\- Three-day weather forecast

\- Current temperature and feels-like temperature

\- Humidity, wind speed, visibility and atmospheric pressure

\- Celsius and Fahrenheit temperature conversion

\- Sunrise and sunset information

\- Local time at the last weather update

\- Animated sunshine, rain, snow, clouds, thunderstorms and fog

\- Night sky with a moon and twinkling stars

\- Automatic weather refresh every five minutes

\- Responsive graphical user interface

\- Invalid location and API error handling



\## Technologies Used



\- C++

\- openFrameworks 0.12.1

\- Visual Studio 2022

\- WeatherAPI.com

\- JSON

\- Git and GitHub



\## API Integration



WeatherView uses WeatherAPI.com to retrieve live weather information through asynchronous HTTP requests.



The JSON response is processed to extract location information, current weather conditions, forecast data and astronomy information.



The weather condition codes returned by the API determine which animated background is displayed.



API Website: https://www.weatherapi.com/



\## Installation and Setup



\### Requirements



\- Windows

\- Visual Studio 2022 with Desktop Development with C++

\- openFrameworks 0.12.1 for Visual Studio

\- A WeatherAPI account and API key

\- Internet connection



\### Clone the Repository



Navigate to the apps/myApps directory inside your openFrameworks installation.



Run the following command:



```bash

git clone https://github.com/Ludgero-code16/Weather-View.git

```



\### Configure the API Key



1\. Create a free account at WeatherAPI.com.

2\. Obtain your personal API key.

3\. Open Windows Environment Variables.

4\. Create a new user variable named WEATHER\_API\_KEY.

5\. Set the variable value to your personal API key.

6\. Restart Visual Studio.



The API key is stored as an environment variable rather than directly inside the source code for security reasons.



\### Run the Application



1\. Open WeatherView.sln in Visual Studio.

2\. Select the x64 build configuration.

3\. Build the solution.

4\. Press F5 to run the application.



If the project cannot locate the openFrameworks dependencies, regenerate it using the openFrameworks Project Generator and select the ofxGui addon.



\## How to Use



1\. Launch the application.

2\. Enter a city name into the search field.

3\. Click Search or press Enter.

4\. View the current weather and three-day forecast.

5\. Select Celsius or Fahrenheit to change the temperature unit.

6\. Use the X button to clear the search field.



The background automatically changes according to the current weather conditions.



\## Programming Techniques



This project demonstrates a range of programming techniques, including:



\- Object-oriented programming

\- Structures and vectors

\- Conditional statements

\- Switch statements

\- Loops and reusable functions

\- Asynchronous HTTP requests

\- JSON data processing

\- Exception handling

\- Input validation

\- Mathematical calculations

\- Particle-based animations

\- Mouse and keyboard event handling



\## Project Structure



Weather-View/

├── src/

│   ├── main.cpp

│   ├── ofApp.h

│   └── ofApp.cpp

├── bin/

│   └── data/

├── WeatherView.sln

├── WeatherView.vcxproj

├── addons.make

├── .gitignore

└── README.md



\## Future Improvements



\- Hourly weather forecasts

\- Interactive weather maps

\- Favourite locations

\- Search history

\- Additional accessibility options



\## Author



Ludgero De Gouveia



Second-Year Computer Science Student



Bath Spa University



Module: CodeLab II



Assessment 2: Data Driven App



\## Acknowledgements



Weather data is provided by WeatherAPI.com.



The application was developed using the openFrameworks creative coding framework.

