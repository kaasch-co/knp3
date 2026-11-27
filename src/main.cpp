/*
 * KNP module 2 Sample starter code using Restinio library (HTTP with C++) for Client-Server
 * and you can also use this in your PRJ3 project
 * Underviser: "Jenny" Jung Min Kim
 *
 * Purpose:
 *   Minimal example showing how to use the Restinio library to handle HTTP protocol and
 *   HTTP-based Client–Server communication. 
 *   (You’ll learn HTTP and implementations in detail in November in the KNP course.)
 *
 * IMPORTANT — Adapt for your PRJ3 project:
 *   ( You will learn these steps in KNP module 2 gradually)
 *   1) Replace book_t/weather_collection/weather_collection_t/book_handler_t
 *      with your own data structure, collections, and handlers. 
 *   2) Update the initial values in main() to match your data and logic.
 *   3) Add the HTTP endpoints you need (GET/POST/PUT/DELETE, etc.).
 */

#include <iostream>
#include <restinio/all.hpp>
#include <json_dto/pub.hpp>
#include <restinio/websocket/websocket.hpp>


//=========================*/
// Example data structure
// TODO later: Replace 'book_t' with your own struct (e.g. something_t).
//=========================*/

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

struct weather_t
{
    
    weather_t() = default;

    weather_t(double id, double date, double time, place_t place, double temperature, std::string humidity)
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
// Todo later: Change this alias for your project type, e.g. vector<something_t>
//=========================*/
using weather_collection_t = std::vector<weather_t>;

namespace rr = restinio::router;
using router_t = rr::express_router_t<>;

namespace rws = restinio::websocket::basic;
using traits_t =
	restinio::traits_t<
		restinio::asio_timer_manager_t,
		restinio::single_threaded_ostream_logger_t,
		router_t>;

using ws_registry_t = std::map< std::uint64_t, rws::ws_handle_t >; // Alias for container with stored websocket handles.
ws_registry_t registry;

//=========================*/
// HTTP handler class
// TODO later: Rename/modify methods for your data model
//=========================*/
class Weather_handler_t
{
public:
    explicit Weather_handler_t(weather_collection_t& weather_collection)
        : weatherStation(weather_collection)
    {}

	Weather_handler_t(const Weather_handler_t& )= delete; 
	Weather_handler_t(Weather_handler_t&&)=delete;

	auto options(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = req->create_response();

		resp.append_header(restinio::http_field::access_control_allow_origin, "*")
			.append_header(restinio::http_field::access_control_allow_methods, "GET, POST, PUT, DELETE, OPTIONS")
			.append_header(restinio::http_field::access_control_allow_headers, "content-type")
			.append_header(restinio::http_field::access_control_max_age, "86400");
		return resp.done();
	}
	auto on_weather_list(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = init_resp(req->create_response());

		resp.set_body(json_dto::to_json(weatherStation));

		return resp.done();
	}
	auto on_new_weather(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = init_resp( req->create_response() );

		try{
			weatherStation.emplace_back(json_dto::from_json< weather_t >( req->body()));	
		}
		catch(const std::exception &){
			mark_as_bad_request( resp );
		}
		return resp.done();

	}
	auto on_weather_get_id(const restinio::request_handle_t& req, rr::route_params_t params) const
	{
		auto resp = init_resp( req->create_response() );

		try{
			std::vector<weather_t> weather_id;
			auto id = restinio::utils::unescape_percent_encoding( params[ "id" ] );

			int int_id = std::stod(id);

			for( std::size_t i = 0; i < weatherStation.size(); ++i )
				{ 
					const auto & b = weatherStation[ i ];
					if( int_id == b.m_id ){
						weather_id.push_back(b);
					}
				}
				resp.set_body(json_dto::to_json(weather_id));
			}
		catch( const std::exception & ) 
		{
		mark_as_bad_request( resp );
		}
		return resp.done();
	}
	auto on_weather_get_date(const restinio::request_handle_t& req, rr::route_params_t params) const 
	{
		auto resp = init_resp( req->create_response() );

		try{
			std::vector<weather_t> weather_date;
			auto date = restinio::utils::unescape_percent_encoding( params[ "date" ] );

			double double_date = std::stod(date);

			for( std::size_t i = 0; i < weatherStation.size(); ++i )
			{ 
				const auto & b = weatherStation[ i ];
				if( double_date == b.m_date ){
					weather_date.push_back(b);
				}
			}
			resp.set_body(json_dto::to_json(weather_date));
		}
		catch( const std::exception & ) 
		{
		mark_as_bad_request( resp );
		}
		return resp.done();
	}
	auto on_weather_get_three(const restinio::request_handle_t& req,rr::route_params_t) const
{
    auto resp = init_resp(req->create_response());

    try
    {
        std::vector<weather_t> result;

        const std::size_t count =
            std::min<std::size_t>(3, weatherStation.size());

        for(std::size_t i = weatherStation.size() - count;
            i < weatherStation.size();
            ++i)
        {
            result.push_back(weatherStation[i]);
        }

        resp.set_body(json_dto::to_json(result));
    }
    catch(const std::exception&)
    {
        mark_as_bad_request(resp);
    }

    return resp.done();
}
	auto on_weather_update(const restinio::request_handle_t& req,rr::route_params_t params)
{
    const auto weatherid =
        restinio::cast_to<std::uint32_t>(params["weatherid"]);

    auto resp = init_resp(req->create_response());

    try
    {
        auto b =
            json_dto::from_json<weather_t>(req->body());

        if(weatherid != 0 && weatherid <= weatherStation.size())
        {
            weatherStation[weatherid - 1] = b;
        }
        else
        {
            mark_as_bad_request(resp);
            resp.set_body(
                "No weather with #" +
                std::to_string(weatherid) + "\n");
        }
    }
    catch(const std::exception&)
    {
        mark_as_bad_request(resp);
    }

    return resp.done();
}	
	auto on_weather_delete(const restinio::request_handle_t& req,rr::route_params_t params)
	{
		auto resp = init_resp(req->create_response());

		try
		{
			const auto weatherid = restinio::cast_to<std::uint32_t>(params["weatherid"]);

			auto item = std::find_if(
				weatherStation.begin(),
				weatherStation.end(),
				[&](const auto& w)
				{
					return w.m_id == weatherid;
				});

			if(item != weatherStation.end())
			{
				weatherStation.erase(item);

				resp.set_body(
					json_dto::to_json(weatherStation));
			}
			else
			{
				mark_as_bad_request(resp);
				resp.set_body(
					"No weather with id " +
					std::to_string(weatherid));
			}
		}
		catch(const std::exception&)
		{
			mark_as_bad_request(resp);
		}

		return resp.done();
	}
	auto on_live_update(const restinio::request_handle_t& req,rr::route_params_t params){

		if (restinio::http_connection_header_t::upgrade == req->header().connection()){
			
			auto wsh = rws::upgrade<traits_t>(
				*req, rws::activation_t::immediate,
				[ &registry ](auto wsh, auto m))
				{
					if (rws::opcode_t::text_frame == m->opcode || 
						rws::opcode_t::binary_frame == m->opcode() || 
						rws::opcode_t::continuation_frame == m->opcode())
					{
						
					wsh->send_message(*m)

					else if (rws::opcode_t::ping_frame == m->opcode() ) {

						auto resp = *m;
						resp.set_opcode(rws::opcode_t::pong_frame);
						wsh->send_message(resp)

					}

					else if (rws::opcode_t::connection_close_frame == m->opcode())
					{
					m_registry.erase(wsh->connection_id());
					}

				}
							m_registry.emplace(wsh->connection_id(), wsh);

			}
			return restinio::request_accepted();
		}
		return restinio::request_rejected();
	}

	



private:
	weather_collection_t & weatherStation;  // TODO: Replace 'weather_collection_t', weatherStation_t with your own ..

	template <typename RESP>
	static RESP init_resp(RESP resp) // you already have this function 
	{
		resp.append_header("Server", "RESTinio sample server") // same as before  
			.append_header_date_field()  // same as before
			.append_header("Content-Type", "application/json") //Todo: Change to "application/json"
			.append_header(restinio::http_field::access_control_allow_origin, "*");  //Todo: add this line to enable CORS - all origin allowed
		return resp;
	}

	static void mark_as_bad_request(auto & resp)  // (auto & resp) with C++20 , if C++17, it should be (RESP & resp)
	{
		resp.header().status_line(restinio::status_bad_request());
	}
};

//=========================*/
// Router setup
// TODO later: Add new endpoints for your project (HTTP POST, PUT, etc.) - we will learn gradually in lecture KNP module2
//=========================*/
auto server_handler(weather_collection_t & weather_collection)
{
	auto router = std::make_unique<router_t>();
	auto handler = std::make_shared<Weather_handler_t>(std::ref(weather_collection));

	auto by = [&](auto method) {
		using namespace std::placeholders;
		return std::bind(method, handler, _1, _2);
	};

	router->add_handler(restinio::http_method_options(), "/", by(&Weather_handler_t::options));

	router->add_handler(restinio::http_method_options(), R"(/:id(\d+))", by(&Weather_handler_t::options));

	router->http_get("/", by(&Weather_handler_t::on_weather_list));
	router->http_post("/", by(&Weather_handler_t::on_new_weather));
	router->http_get("/:id", by(&Weather_handler_t::on_weather_get_id));
	router->http_get("/date/:date", by(&Weather_handler_t::on_weather_get_date));
	router->http_get("/three", by(&Weather_handler_t::on_weather_get_three));
	router->http_delete("/delete", by(&Weather_handler_t::on_weather_delete));

	return router;
}

//=========================*/
// Main entry point
//=========================*/
int main()
{
	using namespace std::chrono;

	try
	{
		using traits_t = restinio::traits_t<
			restinio::asio_timer_manager_t,
			restinio::single_threaded_ostream_logger_t,
			router_t >;

		//=========================*/
		// TODO later: Replace this hardcoded collection with your own initial values
		//=========================*/
		weather_collection_t weather_collection{
			{
				1,
				20261116,
				1200,
				{"Aarhus", 56.1629, 10.2039},
				12.5,
				"75%"
			},
			{
				2,
				20261116,
				1300,
				{"Aarhus", 56.1629, 10.2039},
				13.1,
				"73%"
			},
			{
				3,
				20261116,
				1400,
				{"Aarhus", 56.1629, 10.2039},
				13.8,
				"72%"
			},
			{
				4,
				20261116,
				1500,
				{"Aarhus", 56.1629, 10.2039},
				14.2,
				"70%"
			}
		};

		//=========================*/
		// Run server
		// IMPORTANT:
		//   - "0.0.0.0" means server listens on ALL network interfaces.
		//   - Use Pi's IP + port 8080 to connect from another device.
		//=========================*/
		restinio::run(
			restinio::on_this_thread<traits_t>()
				.address("0.0.0.0")   // For Pi: allow access from outside
				.port(8080)           // Default port, change if needed
				.request_handler(server_handler(weather_collection))
				.read_next_http_message_timelimit(10s)
				.write_http_response_timelimit(1s)
				.handle_request_timeout(1s));
	}
	catch(const std::exception & ex)
	{
		std::cerr << "Error: " << ex.what() << std::endl;
		return 1;
	}

	return 0;
}
