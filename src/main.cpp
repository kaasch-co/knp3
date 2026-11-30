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


#include <restinio/all.hpp>
#include <json_dto/pub.hpp>
#include <restinio/websocket/websocket.hpp>


//=========================*/
// Data structures
//=========================*/

struct place_t
{
	place_t() = default;

	place_t(std::string placename, std::string lat, std::string lon)
		: m_placename{ std::move(placename) }, m_lat{ std::move(lat) }, m_lon{ std::move(lon) }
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
	std::string m_lat{};
	std::string m_lon{};
};

struct weather_t
{
	weather_t() = default;

	weather_t(std::string id, std::string date, std::string time, place_t place, std::string temperature, std::string humidity)
		: m_id( std::move(id) ), m_date( std::move(date) ), m_time( std::move(time) ), m_place( std::move(place) ),
		  m_temperature(std::move(temperature)), m_humidity(std::move(humidity))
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

	std::string m_id{};
	std::string m_date{};
	std::string m_time{};
	place_t m_place;
	std::string m_temperature{};
	std::string m_humidity{};
};

using weather_collection_t = std::vector<weather_t>;

namespace rr = restinio::router;
using router_t = rr::express_router_t<>;

namespace rws = restinio::websocket::basic;
using traits_t =
	restinio::traits_t<
		restinio::asio_timer_manager_t,
		restinio::single_threaded_ostream_logger_t,
		router_t>;

using ws_registry_t = std::map< std::uint64_t, rws::ws_handle_t >;


//=========================*/
// HTTP handler class
//=========================*/
class Weather_handler_t
{
public:
	explicit Weather_handler_t(weather_collection_t& weather_collection, ws_registry_t& registry)
		: weatherStation(weather_collection), m_registry(registry)
	{}

	Weather_handler_t(const Weather_handler_t&) = delete;
	Weather_handler_t(Weather_handler_t&&) = delete;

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
		auto resp = init_resp(req->create_response());

		try
		{
			weatherStation.emplace_back(json_dto::from_json<weather_t>(req->body()));
			sendMessage("POST: id = " + json_dto::from_json<weather_t>(req->body()).m_id);
		}
		catch (const std::exception&)
		{
			mark_as_bad_request(resp);
			std::cout << "Here?" << std::endl;
		}
		return resp.done();
	}

	auto on_weather_get_id(const restinio::request_handle_t& req, rr::route_params_t params) const
	{
		auto resp = init_resp(req->create_response());

		try
		{
			std::vector<weather_t> weather_id;
			auto id = restinio::utils::unescape_percent_encoding(params["id"]);

			for (const auto& b : weatherStation)
			{
				if (id == b.m_id)
				{
					weather_id.push_back(b);
				}
			}
			resp.set_body(json_dto::to_json(weather_id));
		}
		catch (const std::exception&)
		{
			mark_as_bad_request(resp);
		}
		return resp.done();
	}

	auto on_weather_get_time(const restinio::request_handle_t& req,rr::route_params_t params) const
	{
		auto resp = init_resp(req->create_response());

		try
		{
			std::vector<weather_t> weather_time;

			auto time =
				restinio::utils::unescape_percent_encoding(
					params["time"]);

			for (const auto& w : weatherStation)
			{
				if (time == w.m_time)
				{
					weather_time.push_back(w);
				}
			}

			resp.set_body(json_dto::to_json(weather_time));
		}
		catch (const std::exception&)
		{
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_weather_get_date(const restinio::request_handle_t& req, rr::route_params_t params) const
	{
		auto resp = init_resp(req->create_response());

		try
		{
			std::vector<weather_t> weather_date;
			auto date = restinio::utils::unescape_percent_encoding(params["date"]);

			for (const auto& b : weatherStation)
			{
				if (date == b.m_date)
				{
					weather_date.push_back(b);
				}
			}
			resp.set_body(json_dto::to_json(weather_date));
		}
		catch (const std::exception&)
		{
			mark_as_bad_request(resp);
		}
		return resp.done();
	}

	auto on_weather_get_three(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = init_resp(req->create_response());

		try
		{
			std::vector<weather_t> result;

			const std::size_t count = std::min<std::size_t>(3, weatherStation.size());

			for (std::size_t i = weatherStation.size() - count; i < weatherStation.size(); ++i)
			{
				result.push_back(weatherStation[i]);
			}

			resp.set_body(json_dto::to_json(result));
		}
		catch (const std::exception&)
		{
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_weather_update(const restinio::request_handle_t& req, rr::route_params_t params)
	{
		auto resp = init_resp(req->create_response());

		try
		{
			const auto weatherid = restinio::cast_to<std::string>(params["weatherid"]);
			auto w = json_dto::from_json<weather_t>(req->body());

			auto item = std::find_if(
				weatherStation.begin(),
				weatherStation.end(),
				[&](const weather_t& x) { return x.m_id == weatherid; });

			if (item != weatherStation.end())
			{
				w.m_id = weatherid;
				*item = std::move(w);
				sendMessage("PUT: id = " + weatherid);
				resp.set_body(json_dto::to_json(*item));
			}
			else
			{
				mark_as_bad_request(resp);
				resp.set_body("No weather with id " + weatherid);
			}
		}
		catch (const std::exception& err)
		{
			std::cerr << err.what() << std::endl;
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_weather_delete(const restinio::request_handle_t& req, rr::route_params_t params)
	{
		auto resp = init_resp(req->create_response());

		try
		{
			const auto weatherid = restinio::cast_to<std::string>(params["weatherid"]);

			auto item = std::find_if(
				weatherStation.begin(),
				weatherStation.end(),
				[&](const weather_t& w)
				{
					return w.m_id == weatherid;
				});

			if (item != weatherStation.end())
			{
				weatherStation.erase(item);
				sendMessage("DELETE: id = " + weatherid);
				resp.set_body(json_dto::to_json(weatherStation));
			}
			else
			{
				mark_as_bad_request(resp);
				std::cerr << "no weather with given id" << std::endl;
				resp.set_body("No weather with id " + weatherid);
			}
			
		}
		catch (const std::exception& err)
		{
			std::cerr << err.what() << std::endl;
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_live_update(const restinio::request_handle_t& req, rr::route_params_t)
	{
		if (restinio::http_connection_header_t::upgrade == req->header().connection())
		{
			auto wsh = rws::upgrade<traits_t>(
				*req,
				rws::activation_t::immediate,
				[this](auto wsh, auto m)
				{
					if (rws::opcode_t::text_frame == m->opcode() ||
						rws::opcode_t::binary_frame == m->opcode() ||
						rws::opcode_t::continuation_frame == m->opcode())
					{
						wsh->send_message(*m);
					}
					else if (rws::opcode_t::ping_frame == m->opcode())
					{
						auto resp = *m;
						resp.set_opcode(rws::opcode_t::pong_frame);
						wsh->send_message(resp);
					}
					else if (rws::opcode_t::connection_close_frame == m->opcode())
					{
						m_registry.erase(wsh->connection_id());
					}
				});

			m_registry.emplace(wsh->connection_id(), wsh);

			return restinio::request_accepted();
		}
		return restinio::request_rejected();
	}

private:
	weather_collection_t& weatherStation;
	ws_registry_t& m_registry;

	void sendMessage(std::string message) const {
		for (auto [k, v] : m_registry) {
			v->send_message(rws::final_frame, rws::opcode_t::text_frame, message);
		}
	}

	template <typename RESP>
	static RESP init_resp(RESP resp)
	{
		resp.append_header("Server", "RESTinio sample server")
			.append_header_date_field()
			.append_header("Content-Type", "application/json")
			.append_header(restinio::http_field::access_control_allow_origin, "*");
		return resp;
	}

	static void mark_as_bad_request(auto & resp)  // C++20; for C++17 use a template RESP& resp
	{
		resp.header().status_line(restinio::status_bad_request());
	}
};

//=========================*/
// Router setup
//=========================*/
auto server_handler(weather_collection_t& weather_collection, ws_registry_t& registry)
{
	auto router = std::make_unique<router_t>();
	auto handler = std::make_shared<Weather_handler_t>(weather_collection, registry);

	auto by = [&](auto method) {
		using namespace std::placeholders;
		return std::bind(method, handler, _1, _2);
	};

	// CORS preflight
	router->add_handler(restinio::http_method_options(), "/", by(&Weather_handler_t::options));
	router->add_handler(restinio::http_method_options(), R"(/:id(\d+))", by(&Weather_handler_t::options));

	router->http_get("/", by(&Weather_handler_t::on_weather_list));
	router->http_post("/", by(&Weather_handler_t::on_new_weather));
	router->http_get("/three", by(&Weather_handler_t::on_weather_get_three));
	router->http_get("/live", by(&Weather_handler_t::on_live_update));
	router->http_get("/date/:date", by(&Weather_handler_t::on_weather_get_date));
	router->http_get("/time/:time", by(&Weather_handler_t::on_weather_get_time));
	router->http_get(R"(/:id(\d+))", by(&Weather_handler_t::on_weather_get_id));
	router->http_put(R"(/:weatherid(\d+))", by(&Weather_handler_t::on_weather_update));
	router->http_delete(R"(/:weatherid(\d+))", by(&Weather_handler_t::on_weather_delete));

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
		weather_collection_t weather_collection{
			{ "1", "20261116", "1200", { "Aarhus", "56.1629", "10.2039" }, "12.5", "75%" },
			{ "2", "20261116", "1200", { "Aarhus", "56.1629", "10.2039" }, "13.2", "68%" },
			{ "3", "20261116", "1200", { "Aarhus", "56.1629", "10.2039" }, "11.1", "73%" },
			{ "4", "20261116", "1200", { "Aarhus", "56.1629", "10.2039" }, "15.3", "80%" }
		};

		ws_registry_t registry;   

		restinio::run(
			restinio::on_this_thread<traits_t>()
				.address("0.0.0.0")   
				.port(8080)
				.request_handler(server_handler(weather_collection, registry))
				.read_next_http_message_timelimit(10s)
				.write_http_response_timelimit(1s)
				.handle_request_timeout(1s));
	}
	catch (const std::exception& ex)
	{
		std::cerr << "Error: " << ex.what() << std::endl;
		return 1;
	}

	return 0;
}