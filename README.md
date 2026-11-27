**This is KNP Module 2 starting library**

For Starting point: Restinio library kan findes og I kan også bruge til PRJ3 Project for server and client communcation: 

https://gitlab.au.dk/knp-module2/restinio-bundle
start with this and read the wiki at the below, first, test with this whether you can run Restinio library for C++ HTTP protocol on your 

Raspberry Pi (check the guide) , 
https://gitlab.au.dk/knp-module2/restinio-bundle/-/wikis/How-to-complile
when the KNP module2 lecture start, you will learn more about how to implement server and client. 

Raspberry Pi
Raspberry Pi 5 and a web browser on pc for the first step

For testing & verification: Postman installation
(but do NOT register an account, you can use "Continue without an account")
https://learning.postman.com/docs/getting-started/installation-and-updates/

Important Note for KNP Module-2 for 5 weeks (Lecture10-Lecture14) :

**For KNP Module 2 (Lektion 10-Lektion 14): **
There are many new concepts to learn within the 5-week period. 
There are not many books for the combination of modern Web API and C++.
Therefore, it is essential to read the lecture slides (content -> week) in brightspace 
and also note that some lectures have additional links for "forelæsning" for each week.  

The lecture materials provide information and guidance for each week, 
enough to solve the lab exercise and also for your 3rd semester project, 
especially for client and server communication with HTTP protocol 
Modul 2 Lab øvelser blev åbne fra Lektion 10


/ "Jenny" Jung Min Kim (KNP Module 2 underviser)




struct place_t
{

	place_t() = default;

	place_t(std::string m_placename, double m_lat, double m_lon )
		: m_placename{ std::move( m_placename )}, m_lat(m_lat ), m_lon(m_lon)
	{}

	template < typename JSON_IO >
	void json_io(JSON_IO & io)
	{
		io
			& json_dto::mandatory("place", m_placename)
			& json_dto::mandatory("lat", m_lat)
			& json_dto::mandatory("lon", m_lon);
	}

	std::string m_placename;
	double m_lat;
	double m_lon;

};


struct weatherStation_t
{
    
    weatherStation_t() = default;

    weatherStation_t(double id, double date, double time, place_t place, double temperature, std::string humidity)
        : m_id{id}, m_date{date}, m_time{time}, m_place(place), m_temperature{temperature},m_humidity{std::move(humidity)}
    {}

	template < typename JSON_IO >
	void json_io(JSON_IO & io)
	{
		io
			& json_dto::mandatory("id", m_id)
			& json_dto::mandatory("date", m_date)
			& json_dto::mandatory("time", m_time)
			& json_dto::mandatory("place", m_place)
			& json_dto::mandatory("temperature", m_temperature)
			& json_dto::mandatory("humidity", m_humidity);
	}

	double m_id;
    double m_date;
    double m_time;
    place_t m_place;
    double m_temperature;
    std::string m_humidity;
};


//=========================*/
// Router setup
// TODO later: Add new endpoints for your project (HTTP POST, PUT, etc.) - we will learn gradually in lecture KNP module2
//=========================*/
auto server_handler(weather_collection_t & weather_collection) //replace book_ .. 
{
	auto router = std::make_unique<router_t>();
	auto handler = std::make_shared Weather_handler_t>(std::ref(weather_collection));

	auto by = [&](auto method) {
		using namespace std::placeholders;
		return std::bind(method, handler, _1, _2);
	};

	// Example: GET /
	router->http_get("/", by( Weather_handler_t::on_weather_list));  //replace book_ .. 
	router->http_post( "/", by( &Weather_handler_t::on_new_weather) );
	router->http_get( "/:id",by( &Weather_handler_t::on_weather_get_id) );
	router->http_get( "/date/:date",  by(&Weather_handler_t::on_get_date));
	router->http_get( "/three",  by(&Weather_handler_t::on_get_three));

	return router;
}



auto options = [](auto reg, auto)
	{
		auto resp = req->create_responds();

		resp.append_header(restinio::http_field::access_control_allow_origin, "*")
			.append_header(restinio::http_field::access_control_allow_methods, "GET, POST, PUT, DELETE, OPTIONS")
			.append_header(restinio::http_field::access_control_allow_headers, "content-type")
			.append_header(restinio::http_field::access_control_max_age, "86400")
		return resp.done();
	};

	auto router



	class Weather_handler_t
{
public:
    explicit Weather_handler_t(weather_collection_t& weather_collection)
        : weatherStation(weather_collection)
    {}

	Weather_handler_t(const Weather_handler_t& )= delete; 
	Weather_handler_t(Weather_handler_t&&)=delete;

	auto options = [](auto reg, auto)
	{
		auto resp = req->create_responds();

		resp.append_header(restinio::http_field::access_control_allow_origin, "*")
			.append_header(restinio::http_field::access_control_allow_methods, "GET, POST, PUT, DELETE, OPTIONS")
			.append_header(restinio::http_field::access_control_allow_headers, "content-type")
			.append_header(restinio::http_field::access_control_max_age, "86400")
		return resp.done();
	};

	auto on_weather_list(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = init_resp(req->create_response());

		resp.set_body(json_dto::to_json(weatherStation_t));

		return resp.done();
	}
	auto on_new_weather(){
	}
	auto on_weather_get_id(){}
	auto on_weather_get_date(){}


private:
	weather_collection_t & weatherStation_t;  // TODO: Replace 'weather_collection_t', weatherStation_t with your own ..

	template < typename RESP >
	static RESP init_resp(RESP resp)
	{
		resp
			.append_header("Server", "RESTinio sample server /v.0.6")
			.append_header_date_field()
			.append_header("Content-Type", "text/plain; charset=utf-8");
		return resp;
	}

	static void mark_as_bad_request(auto & resp)  // (auto & resp) with C++20 , if C++17, it should be (RESP & resp)
	{
		resp.header().status_line(restinio::status_bad_request());
	}
};