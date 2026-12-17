#include "ofApp.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

// Initialise the application
void ofApp::setup() {

	ofSetWindowTitle("WeatherView");
	ofSetFrameRate(60);
	ofEnableAlphaBlending();
	ofSetCircleResolution(80);

	// Load Windows fonts
	bool a = titleFont.load(
		"C:/Windows/Fonts/arial.ttf", 30, true, true);

	bool b = temperatureFont.load(
		"C:/Windows/Fonts/arial.ttf", 76, true, true);

	bool c = normalFont.load(
		"C:/Windows/Fonts/arial.ttf", 19, true, true);

	bool d = smallFont.load(
		"C:/Windows/Fonts/arial.ttf", 14, true, true);

	fontsLoaded = a && b && c && d;

	// Generate weather particles
	for (int i = 0; i < 250; i++) {

		WeatherParticle particle;

		particle.x = ofRandom(0.0f, designWidth);
		particle.y = ofRandom(0.0f, designHeight);
		particle.speed = ofRandom(2.0f, 8.0f);
		particle.size = ofRandom(1.0f, 5.0f);

		particles.push_back(particle);
	}

	// Retrieve API key securely
	const char * key = std::getenv("WEATHER_API_KEY");

	if (key != nullptr) {
		apiKey = key;
	}

	ofRegisterURLNotification(this);

	weatherMode = 3;

	if (apiKey.empty()) {
		statusMessage = "API key missing.";
	} else {
		fetchWeather(cityInput);
	}
}

// Update weather animations
void ofApp::update() {

	// Corrected data type conversion
	float deltaTime = (std::min)(
		static_cast<float>(ofGetLastFrameTime()),
		0.05f);

	for (auto & particle : particles) {

		// Rain and thunderstorms
		if (weatherMode == 2 || weatherMode == 5) {

			particle.y += particle.speed * 180 * deltaTime;
			particle.x -= 100 * deltaTime;
		}

		// Snow animation
		else if (weatherMode == 4) {

			particle.y += particle.speed * 22 * deltaTime;

			particle.x += std::sin(
							  ofGetElapsedTimef() + particle.y)
				* 30 * deltaTime;
		}

		// Reset particles
		if (particle.y > designHeight) {

			particle.y = 0;
			particle.x = ofRandom(0.0f, designWidth);
		}

		if (particle.x < 0) {
			particle.x = designWidth;
		}

		if (particle.x > designWidth) {
			particle.x = 0;
		}
	}

	// Automatic refresh every five minutes
	if (!loading && !savedCity.empty() && ofGetElapsedTimef() - lastRequestTime >= 300) {

		fetchWeather(savedCity);
	}
}

// Draw application
void ofApp::draw() {

	ofBackground(12, 20, 35);

	// Responsive window scaling
	uiScale = (std::min)(

		static_cast<float>(ofGetWidth()) / designWidth,

		static_cast<float>(ofGetHeight()) / designHeight

	);

	if (uiScale <= 0) {
		return;
	}

	offsetX = (ofGetWidth() - designWidth * uiScale) / 2;

	offsetY = (ofGetHeight() - designHeight * uiScale) / 2;

	ofPushMatrix();

	ofTranslate(offsetX, offsetY);
	ofScale(uiScale, uiScale);

	drawBackground();
	drawDashboard();

	ofPopMatrix();
}

// Encode city names for API requests
std::string ofApp::encodeURL(
	const std::string & value) {

	std::ostringstream encoded;

	encoded << std::hex << std::uppercase;

	for (unsigned char character : value) {

		if (std::isalnum(character) || character == '-' || character == '_' || character == '.' || character == '~') {

			encoded << character;
		} else {

			encoded << '%'
					<< std::setw(2)
					<< std::setfill('0')
					<< static_cast<int>(character);
		}
	}

	return encoded.str();
}

// Retrieve weather and forecast
void ofApp::fetchWeather(
	const std::string & city) {

	if (loading) {
		return;
	}

	size_t first = city.find_first_not_of(" \t");

	if (first == std::string::npos) {

		statusMessage = "Please enter a city.";
		return;
	}

	if (apiKey.empty()) {

		statusMessage = "Weather API key is missing.";
		return;
	}

	size_t last = city.find_last_not_of(" \t");

	requestedCity = city.substr(
		first,
		last - first + 1);

	loading = true;

	lastRequestTime = ofGetElapsedTimef();

	statusMessage = "Retrieving weather information...";

	std::string url =

		"https://api.weatherapi.com/v1/forecast.json?key="

		+ encodeURL(apiKey)

		+ "&q="

		+ encodeURL(requestedCity)

		+ "&days=3&aqi=no&alerts=no";

	// Asynchronous API request
	ofLoadURLAsync(url, "weatherRequest");
}

// Process API response
void ofApp::urlResponse(
	ofHttpResponse & response) {

	if (response.request.name != "weatherRequest") {
		return;
	}

	loading = false;

	// Handle API errors
	if (response.status != 200) {

		statusMessage = "Unable to retrieve weather.";

		try {

			ofJson error = ofJson::parse(
				response.data.getText());

			int code = error.at("error")
						   .at("code")
						   .get<int>();

			switch (code) {

			case 1006:

				statusMessage = "Location not found.";
				break;

			case 2006:

				statusMessage = "Invalid API key.";
				break;

			case 2007:

				statusMessage = "API usage limit reached.";
				break;

			case 2008:
			case 2009:

				statusMessage = "API account access error.";
				break;
			}
		}

		catch (const std::exception &) {

			if (response.status == 401 || response.status == 403) {

				statusMessage = "API key or access error.";
			}
		}

		if (weather.available) {

			statusMessage += " Showing previous weather.";
		}

		return;
	}

	try {

		ofJson json = ofJson::parse(
			response.data.getText());

		WeatherData result;

		const auto & location = json.at("location");

		const auto & current = json.at("current");

		// Location information
		result.city = location.at("name").get<std::string>();

		result.country = location.at("country").get<std::string>();

		result.localTime = location.at("localtime").get<std::string>();

		// Current weather
		result.temperature = current.at("temp_c").get<float>();

		result.feelsLike = current.at("feelslike_c").get<float>();

		result.humidity = current.at("humidity").get<int>();

		result.windSpeed = current.at("wind_kph").get<float>();

		result.visibility = current.at("vis_km").get<float>();

		result.pressure = current.at("pressure_mb").get<float>();

		result.condition = current.at("condition")
							   .at("text")
							   .get<std::string>();

		result.conditionCode = current.at("condition")
								   .at("code")
								   .get<int>();

		result.isDay = current.at("is_day").get<int>() == 1;

		// Three-day weather forecast
		const auto & forecastDays =

			json.at("forecast").at("forecastday");

		for (const auto & item : forecastDays) {

			ForecastDay day;

			day.date = item.at("date").get<std::string>();

			day.maxTemp = item.at("day")
							  .at("maxtemp_c")
							  .get<float>();

			day.minTemp = item.at("day")
							  .at("mintemp_c")
							  .get<float>();

			day.condition = item.at("day")
								.at("condition")
								.at("text")
								.get<std::string>();

			day.conditionCode = item.at("day")
									.at("condition")
									.at("code")
									.get<int>();

			result.forecast.push_back(day);
		}

		// Sunrise and sunset
		if (!forecastDays.empty()) {

			result.sunrise = forecastDays.at(0)
								 .at("astro")
								 .at("sunrise")
								 .get<std::string>();

			result.sunset = forecastDays.at(0)
								.at("astro")
								.at("sunset")
								.get<std::string>();
		}

		result.available = true;

		weather = result;

		// Automatically change the weather animation
		weatherMode = getWeatherMode(

			weather.conditionCode,

			weather.isDay

		);

		savedCity = requestedCity;

		statusMessage = weather.forecast.size() < 3

			? "Weather updated. Limited forecast available."

			: "Weather updated successfully.";
	}

	catch (const std::exception &) {

		statusMessage = "Error processing weather data.";

		if (weather.available) {

			statusMessage += " Showing previous weather.";
		}
	}
}

// Select weather animation using API condition codes
int ofApp::getWeatherMode(
	int code,
	bool isDay) {

	switch (code) {

	// Sunny or clear night
	case 1000:

		return isDay ? 1 : 6;

	// Partly cloudy
	case 1003:

		return 8;

	// Cloudy
	case 1006:
	case 1009:

		return 3;

	// Fog and mist
	case 1030:
	case 1135:
	case 1147:

		return 7;

	// Thunderstorms
	case 1087:
	case 1273:
	case 1276:
	case 1279:
	case 1282:

		return 5;

	// Snow and ice
	case 1066:
	case 1069:
	case 1072:
	case 1114:
	case 1117:
	case 1168:
	case 1171:
	case 1204:
	case 1207:
	case 1210:
	case 1213:
	case 1216:
	case 1219:
	case 1222:
	case 1225:
	case 1237:
	case 1249:
	case 1252:
	case 1255:
	case 1258:
	case 1261:
	case 1264:

		return 4;

	// Rain and drizzle
	case 1063:
	case 1150:
	case 1153:
	case 1180:
	case 1183:
	case 1186:
	case 1189:
	case 1192:
	case 1195:
	case 1198:
	case 1201:
	case 1240:
	case 1243:
	case 1246:

		return 2;

	default:

		return 3;
	}
}

// Draw weather background
void ofApp::drawBackground() {

	ofColor top(35, 135, 220);

	ofColor bottom(150, 220, 255);

	switch (weatherMode) {

	case 2:

		top = ofColor(35, 50, 75);

		bottom = ofColor(95, 120, 145);

		break;

	case 3:

		top = ofColor(90, 110, 135);

		bottom = ofColor(175, 190, 205);

		break;

	case 4:

		top = ofColor(80, 120, 165);

		bottom = ofColor(200, 225, 245);

		break;

	case 5:

		top = ofColor(15, 20, 35);

		bottom = ofColor(55, 65, 85);

		break;

	case 7:

		top = ofColor(100, 115, 125);

		bottom = ofColor(195, 205, 210);

		break;
	}

	// Darker background during nighttime
	if (weatherMode == 6 || (weather.available && !weather.isDay)) {

		top = ofColor(

			top.r * 0.18f,

			top.g * 0.20f,

			top.b * 0.30f

		);

		bottom = ofColor(

			bottom.r * 0.22f,

			bottom.g * 0.24f,

			bottom.b * 0.35f

		);
	}

	// Draw gradient background
	ofMesh background;

	background.setMode(OF_PRIMITIVE_TRIANGLE_FAN);

	background.addVertex(
		glm::vec3(0, 0, 0));

	background.addColor(ofFloatColor(top));

	background.addVertex(
		glm::vec3(designWidth, 0, 0));

	background.addColor(ofFloatColor(top));

	background.addVertex(
		glm::vec3(designWidth, designHeight, 0));

	background.addColor(ofFloatColor(bottom));

	background.addVertex(
		glm::vec3(0, designHeight, 0));

	background.addColor(ofFloatColor(bottom));

	ofSetColor(255);

	background.draw();

	// Draw appropriate animation
	switch (weatherMode) {

	case 1:

		drawSun(875, 190);
		break;

	case 2:

		drawClouds(true);
		drawRain(false);
		break;

	case 3:

		drawClouds(false);
		break;

	case 4:

		drawClouds(false);
		drawSnow();
		break;

	case 5:

		drawClouds(true);
		drawRain(true);
		drawLightning();
		break;

	case 6:

		drawStars();
		drawMoon(875, 190);
		break;

	case 7:

		drawFog();
		break;

	case 8:

		if (weather.isDay) {

			drawSun(875, 190);
		} else {

			drawStars();
			drawMoon(875, 190);
		}

		drawClouds(false);

		break;
	}
}

// Animated sun
void ofApp::drawSun(float x, float y) {

	// Sun glow
	for (int radius = 140; radius > 55; radius--) {

		ofSetColor(255, 220, 100, 5);

		ofDrawCircle(x, y, radius);
	}

	ofSetColor(255, 220, 75);

	ofDrawCircle(x, y, 60);

	// Rotating sun rays
	ofPushMatrix();

	ofTranslate(x, y);

	ofRotateDeg(ofGetElapsedTimef() * 8);

	ofSetColor(255, 235, 150);

	ofSetLineWidth(4);

	for (int i = 0; i < 12; i++) {

		float angle = ofDegToRad(i * 30);

		ofDrawLine(

			std::cos(angle) * 78,

			std::sin(angle) * 78,

			std::cos(angle) * 110,

			std::sin(angle) * 110

		);
	}

	ofPopMatrix();
}

// Moon
void ofApp::drawMoon(float x, float y) {

	for (int radius = 100; radius > 60; radius--) {

		ofSetColor(230, 240, 255, 3);

		ofDrawCircle(x, y, radius);
	}

	ofSetColor(245, 240, 215);

	ofDrawCircle(x, y, 60);

	// Moon craters
	ofSetColor(210, 210, 190);

	ofDrawCircle(x - 20, y - 15, 12);

	ofDrawCircle(x + 22, y + 18, 15);

	ofDrawCircle(x + 12, y - 28, 8);
}

// Reusable cloud drawing function
void ofApp::drawCloud(
	float x,
	float y,
	float size) {

	ofDrawEllipse(x, y, size * 2.3f, size);

	ofDrawCircle(

		x - size * 0.5f,

		y - size * 0.15f,

		size * 0.5f

	);

	ofDrawCircle(

		x,

		y - size * 0.35f,

		size * 0.6f

	);

	ofDrawCircle(

		x + size * 0.5f,

		y - size * 0.1f,

		size * 0.45f

	);
}

// Moving clouds
void ofApp::drawClouds(bool dark) {

	bool night = weather.available && !weather.isDay;

	if (dark || night) {

		ofSetColor(75, 90, 120, 180);
	} else {

		ofSetColor(245, 250, 255, 180);
	}

	int cloudCount = weatherMode == 8 ? 4 : 7;

	for (int i = 0; i < cloudCount; i++) {

		float x = std::fmod(

					  i * 245.0f + ofGetElapsedTimef() * 23,

					  designWidth + 400

					  )
			- 200;

		float y = 120 + (i % 3) * 105;

		drawCloud(x, y, 85 + i % 3 * 20);
	}
}

// Falling rain
void ofApp::drawRain(bool heavy) {

	ofSetColor(175, 215, 255, 170);

	ofSetLineWidth(2);

	for (const auto & particle : particles) {

		ofDrawLine(

			particle.x,

			particle.y,

			particle.x - (heavy ? 10 : 5),

			particle.y + (heavy ? 30 : 18)

		);
	}
}

// Falling snow
void ofApp::drawSnow() {

	ofSetColor(255, 255, 255, 220);

	for (const auto & particle : particles) {

		ofDrawCircle(

			particle.x,

			particle.y,

			particle.size

		);
	}
}

// Moving fog
void ofApp::drawFog() {

	for (int i = 0; i < 12; i++) {

		float x = std::fmod(

					  i * 200.0f + ofGetElapsedTimef() * 15,

					  designWidth + 600

					  )
			- 300;

		float y = 100 + (i % 6) * 110;

		ofSetColor(230, 235, 240, 35);

		ofDrawEllipse(x, y, 650, 180);
	}
}

// Twinkling stars
void ofApp::drawStars() {

	for (const auto & particle : particles) {

		float brightness = ofMap(

			std::sin(
				ofGetElapsedTimef() + particle.x),

			-1, 1, 80, 255

		);

		ofSetColor(

			255,

			255,

			255,

			static_cast<int>(brightness)

		);

		ofDrawCircle(

			particle.x,

			particle.y,

			particle.size * 0.45f

		);
	}
}

// Animated lightning
void ofApp::drawLightning() {

	if (std::fmod(
			ofGetElapsedTimef(), 8.0f)
		< 0.15f) {

		ofSetColor(255, 245, 180);

		ofSetLineWidth(4);

		ofDrawLine(920, 0, 840, 120);

		ofDrawLine(840, 120, 900, 110);

		ofDrawLine(900, 110, 800, 280);
	}
}

// Celsius and Fahrenheit conversion
std::string ofApp::formatTemperature(float celsius) {

	float temperature = useFahrenheit

		? celsius * 9.0f / 5.0f + 32

		: celsius;

	std::string degree = fontsLoaded

		? "\xC2\xB0"

		: " ";

	return ofToString(temperature, 1)

		+ degree

		+ (useFahrenheit ? "F" : "C");
}

// Draw text with font fallback
void ofApp::drawText(

	const std::string & text,

	float x,

	float y,

	ofTrueTypeFont & font,

	float maxWidth

) {

	std::string display = text;

	auto textWidth = [&](const std::string & value) -> float {
		if (fontsLoaded) {

			return static_cast<float>(
				font.stringWidth(value));
		}

		return static_cast<float>(
			value.size() * 8);
	};

	// Prevent text from overflowing panels
	if (maxWidth > 0 && textWidth(display) > maxWidth) {

		while (!display.empty() && textWidth(display + "...") > maxWidth) {

			size_t position = display.size() - 1;

			// Protect UTF-8 characters
			while (position > 0 &&

				(static_cast<unsigned char>(
					 display[position])
					& 0xC0)
					== 0x80) {

				position--;
			}

			display.resize(position);
		}

		display += "...";
	}

	if (fontsLoaded) {

		font.drawString(display, x, y);
	} else {

		ofDrawBitmapString(display, x, y);
	}
}

// Reusable weather information cards
void ofApp::drawWeatherCard(

	const std::string & label,

	const std::string & value,

	float x,

	float y

) {

	ofSetColor(10, 25, 45, 190);

	ofDrawRectRounded(x, y, 286, 92, 13);

	ofSetColor(180, 205, 230);

	drawText(

		label,

		x + 18,

		y + 28,

		smallFont

	);

	ofSetColor(255);

	drawText(

		value,

		x + 18,

		y + 68,

		titleFont,

		250

	);
}

// Weather icons for forecast
void ofApp::drawWeatherIcon(

	int code,

	float x,

	float y

) {

	int mode = getWeatherMode(code, true);

	ofPushStyle();

	// Sunny or partly cloudy
	if (mode == 1 || mode == 8) {

		ofSetColor(255, 215, 90);

		ofDrawCircle(x, y - 5, 13);

		ofSetLineWidth(2);

		for (int i = 0; i < 8; i++) {

			float angle = ofDegToRad(i * 45);

			ofDrawLine(

				x + std::cos(angle) * 17,

				y - 5 + std::sin(angle) * 17,

				x + std::cos(angle) * 21,

				y - 5 + std::sin(angle) * 21

			);
		}
	}

	// Cloudy weather icon
	if (mode == 2 || mode == 3 || mode == 4 || mode == 5 || mode == 8) {

		ofSetColor(220, 235, 250);

		drawCloud(

			x + (mode == 8 ? 10 : 0),

			y + 5,

			15

		);
	}

	// Rain icon
	if (mode == 2 || mode == 5) {

		ofSetColor(110, 190, 255);

		ofSetLineWidth(2);

		for (int i = 0; i < 3; i++) {

			ofDrawLine(

				x - 10 + i * 10,

				y + 15,

				x - 13 + i * 10,

				y + 24

			);
		}
	}

	// Snow icon
	if (mode == 4) {

		ofSetColor(255);

		for (int i = 0; i < 3; i++) {

			ofDrawCircle(

				x - 10 + i * 10,

				y + 20,

				2

			);
		}
	}

	// Storm icon
	if (mode == 5) {

		ofSetColor(255, 220, 70);

		ofSetLineWidth(3);

		ofDrawLine(x + 3, y + 5, x - 3, y + 17);

		ofDrawLine(x - 3, y + 17, x + 5, y + 15);

		ofDrawLine(x + 5, y + 15, x - 2, y + 27);
	}

	// Fog icon
	if (mode == 7) {

		ofSetColor(210, 225, 240);

		ofSetLineWidth(3);

		for (int i = 0; i < 4; i++) {

			ofDrawLine(

				x - 18,

				y - 12 + i * 8,

				x + 18,

				y - 12 + i * 8

			);
		}
	}

	ofPopStyle();
}

// Draw three-day forecast panel
void ofApp::drawForecast() {

	ofSetColor(10, 25, 45, 195);

	ofDrawRectRounded(650, 300, 418, 272, 18);

	ofSetColor(255);

	drawText(

		"3-Day Forecast",

		670,

		335,

		titleFont

	);

	if (weather.forecast.empty()) {

		drawText(

			"Forecast unavailable",

			670,

			390,

			normalFont

		);

		return;
	}

	for (size_t i = 0;

		i < weather.forecast.size() && i < 3;

		i++) {

		const ForecastDay & day = weather.forecast[i];

		float y = 370 + static_cast<float>(i) * 70;

		drawWeatherIcon(

			day.conditionCode,

			688,

			y + 8

		);

		std::string dayName =

			i == 0 ? "Today" :

			i == 1 ? "Tomorrow"
				   :

				   day.date;

		ofSetColor(255);

		drawText(

			dayName,

			725,

			y,

			normalFont

		);

		ofSetColor(180, 205, 230);

		drawText(

			day.condition,

			725,

			y + 24,

			smallFont,

			190

		);

		ofSetColor(255);

		drawText(

			"H " + formatTemperature(day.maxTemp),

			930,

			y,

			normalFont,

			125

		);

		ofSetColor(180, 205, 230);

		drawText(

			"L " + formatTemperature(day.minTemp),

			930,

			y + 25,

			smallFont,

			125

		);

		if (i < 2) {

			ofSetColor(255, 255, 255, 35);

			ofSetLineWidth(1);

			ofDrawLine(

				670,

				y + 38,

				1048,

				y + 38

			);
		}
	}
}

// Draw main dashboard
void ofApp::drawDashboard() {

	// Application title
	ofSetColor(255);

	drawText(

		"WeatherView",

		32,

		48,

		titleFont

	);

	// Celsius and Fahrenheit toggle
	ofSetColor(10, 25, 45, 210);

	ofDrawRectRounded(900, 18, 168, 42, 10);

	ofSetColor(35, 135, 220);

	ofDrawRectRounded(

		useFahrenheit ? 984 : 900,

		18,

		84,

		42,

		10

	);

	ofSetColor(255);

	drawText(

		fontsLoaded ? "\xC2\xB0"
					  "C"
					: "C",

		930,

		46,

		normalFont

	);

	drawText(

		fontsLoaded ? "\xC2\xB0"
					  "F"
					: "F",

		1014,

		46,

		normalFont

	);

	// Search input
	ofSetColor(10, 25, 45, 205);

	ofDrawRectRounded(32, 80, 468, 48, 10);

	if (inputActive) {

		ofNoFill();

		ofSetColor(100, 200, 255);

		ofSetLineWidth(2);

		ofDrawRectRounded(32, 80, 468, 48, 10);

		ofFill();
	}

	std::string inputDisplay = cityInput;

	if (cityInput.empty()) {

		inputDisplay = "Enter a city...";

		ofSetColor(170, 190, 210);
	} else {

		ofSetColor(255);
	}

	if (inputActive &&

		std::fmod(
			ofGetElapsedTimef(), 1.0f)
			< 0.5f) {

		inputDisplay += "|";
	}

	drawText(

		inputDisplay,

		48,

		111,

		normalFont,

		395

	);

	// Clear search field button
	ofSetColor(70, 95, 125);

	ofDrawRectRounded(454, 87, 38, 34, 7);

	ofSetColor(255);

	drawText("X", 466, 110, normalFont);

	// Search button
	ofSetColor(30, 115, 200);

	ofDrawRectRounded(512, 80, 110, 48, 10);

	ofSetColor(255);

	drawText(

		loading ? "Wait..." : "Search",

		535,

		111,

		normalFont

	);

	// Main weather information panel
	ofSetColor(10, 25, 45, 185);

	ofDrawRectRounded(32, 145, 590, 220, 18);

	if (weather.available) {

		ofSetColor(255);

		drawText(

			weather.city + ", " + weather.country,

			52,

			185,

			titleFont,

			550

		);

		drawText(

			formatTemperature(weather.temperature),

			52,

			272,

			temperatureFont,

			550

		);

		drawText(

			weather.condition,

			52,

			315,

			titleFont,

			550

		);

		ofSetColor(180, 210, 235);

		drawText(

			"Feels like " + formatTemperature(weather.feelsLike),

			52,

			345,

			normalFont

		);

		// Humidity
		drawWeatherCard(

			"Humidity",

			ofToString(weather.humidity) + "%",

			32,

			380

		);

		// Wind speed
		drawWeatherCard(

			"Wind Speed",

			ofToString(weather.windSpeed, 1) + " km/h",

			336,

			380

		);

		// Visibility
		drawWeatherCard(

			"Visibility",

			ofToString(weather.visibility, 1) + " km",

			32,

			480

		);

		// Pressure
		drawWeatherCard(

			"Pressure",

			ofToString(weather.pressure, 0) + " hPa",

			336,

			480

		);
	} else {

		ofSetColor(255);

		drawText(

			"Search for a city",

			52,

			220,

			titleFont

		);

		drawText(

			"Weather information will appear here.",

			52,

			265,

			normalFont

		);
	}

	// Weather forecast
	drawForecast();

	// Sunrise, sunset and local time
	std::vector<std::string> labels = {

		"Sunrise",

		"Sunset",

		"Local time (last update)"
	};

	std::vector<std::string> values = {

		weather.sunrise.empty()

			? "--"

			: weather.sunrise,

		weather.sunset.empty()

			? "--"

			: weather.sunset,

		weather.localTime.size() >= 16

			? weather.localTime.substr(11, 5)

			: "--"

	};

	for (int i = 0; i < 3; i++) {

		float x = 32 + i * 350;

		ofSetColor(10, 25, 45, 190);

		ofDrawRectRounded(x, 590, 336, 65, 10);

		ofSetColor(180, 205, 230);

		drawText(

			labels[i],

			x + 16,

			613,

			smallFont

		);

		ofSetColor(255);

		drawText(

			values[i],

			x + 16,

			642,

			normalFont

		);
	}

	// Status information
	ofSetColor(10, 25, 45, 210);

	ofDrawRectRounded(32, 668, 1036, 28, 5);

	ofSetColor(255);

	drawText(

		statusMessage,

		44,

		687,

		smallFont,

		780

	);

	// WeatherAPI acknowledgement
	ofSetColor(180, 205, 230);

	drawText(

		"WeatherAPI.com",

		930,

		687,

		smallFont

	);
}

// Check if the mouse is inside a button
bool ofApp::inside(

	float x,

	float y,

	float bx,

	float by,

	float width,

	float height

) {

	return x >= bx &&

		x <= bx + width &&

		y >= by &&

		y <= by + height;
}

// Keyboard interaction
void ofApp::keyPressed(int key) {

	if (key == OF_KEY_RETURN) {

		inputActive = false;

		fetchWeather(cityInput);

		return;
	}

	if (!inputActive) {
		return;
	}

	if (key == OF_KEY_BACKSPACE) {

		if (!cityInput.empty()) {

			cityInput.pop_back();
		}
	} else if (

		key >= 32 &&

		key <= 126 &&

		cityInput.size() < 45

	) {

		cityInput += static_cast<char>(key);
	}
}

// Mouse interaction
void ofApp::mousePressed(

	int x,

	int y,

	int button

) {

	if (uiScale <= 0) {
		return;
	}

	// Convert mouse coordinates
	float mx = (x - offsetX) / uiScale;

	float my = (y - offsetY) / uiScale;

	// Activate input field
	inputActive = inside(

		mx,

		my,

		32,

		80,

		468,

		48

	);

	// Clear search field
	if (inside(mx, my, 454, 87, 38, 34)) {

		cityInput.clear();

		inputActive = true;

		return;
	}

	// Search button
	if (inside(mx, my, 512, 80, 110, 48)) {

		inputActive = false;

		fetchWeather(cityInput);
	}

	// Celsius button
	if (inside(mx, my, 900, 18, 84, 42)) {

		useFahrenheit = false;
	}

	// Fahrenheit button
	if (inside(mx, my, 984, 18, 84, 42)) {

		useFahrenheit = true;
	}
}

// Clean up when closing the application
void ofApp::exit() {

	ofUnregisterURLNotification(this);
}
