#pragma once

#include "ofMain.h"
#include <string>
#include <vector>

struct WeatherParticle {
	float x;
	float y;
	float speed;
	float size;
};

struct ForecastDay {
	std::string date;
	std::string condition;

	float maxTemp = 0;
	float minTemp = 0;

	int conditionCode = 0;
};

struct WeatherData {
	std::string city;
	std::string country;
	std::string condition;
	std::string localTime;
	std::string sunrise;
	std::string sunset;

	float temperature = 0;
	float feelsLike = 0;
	float windSpeed = 0;
	float visibility = 0;
	float pressure = 0;

	int humidity = 0;
	int conditionCode = 0;

	bool isDay = true;
	bool available = false;

	std::vector<ForecastDay> forecast;
};

class ofApp : public ofBaseApp {

public:
	void setup();
	void update();
	void draw();
	void exit();

	void keyPressed(int key);
	void mousePressed(int x, int y, int button);

	// API functions
	void fetchWeather(const std::string & city);
	void urlResponse(ofHttpResponse & response);

	std::string encodeURL(const std::string & value);
	std::string formatTemperature(float celsius);

	// Weather animations
	int getWeatherMode(int code, bool isDay);

	void drawBackground();
	void drawSun(float x, float y);
	void drawMoon(float x, float y);
	void drawCloud(float x, float y, float size);
	void drawClouds(bool dark);
	void drawRain(bool heavy);
	void drawSnow();
	void drawFog();
	void drawStars();
	void drawLightning();

	// Dashboard functions
	void drawDashboard();
	void drawForecast();
	void drawWeatherIcon(int code, float x, float y);

	void drawWeatherCard(
		const std::string & label,
		const std::string & value,
		float x,
		float y);

	void drawText(
		const std::string & text,
		float x,
		float y,
		ofTrueTypeFont & font,
		float maxWidth = 0);

	bool inside(
		float x, float y,
		float bx, float by,
		float width, float height);

	// Application data
	WeatherData weather;

	std::vector<WeatherParticle> particles;

	std::string apiKey;
	std::string cityInput = "Manchester";
	std::string requestedCity;
	std::string savedCity;

	std::string statusMessage = "Starting WeatherView...";

	bool loading = false;
	bool inputActive = false;
	bool useFahrenheit = false;
	bool fontsLoaded = false;

	int weatherMode = 1;

	float lastRequestTime = 0;

	// Responsive dashboard dimensions
	const float designWidth = 1100;
	const float designHeight = 700;

	float uiScale = 1;
	float offsetX = 0;
	float offsetY = 0;

	ofTrueTypeFont titleFont;
	ofTrueTypeFont temperatureFont;
	ofTrueTypeFont normalFont;
	ofTrueTypeFont smallFont;
};
