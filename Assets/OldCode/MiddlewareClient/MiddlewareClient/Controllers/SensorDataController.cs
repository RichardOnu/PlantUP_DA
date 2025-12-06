using Microsoft.AspNetCore.Mvc;
using MiddlewareClient.Models;
using Supabase;

namespace MiddlewareClient.Controllers
{
    [ApiController]
    [Route("api/sensordata")]
    public class SensorDataController : ControllerBase
    {
        private readonly Client _supabaseClient;

        // 🔹 Der Controller bekommt den Supabase-Client über Dependency Injection (aus Program.cs)
        public SensorDataController(Client supabaseClient)
        {
            _supabaseClient = supabaseClient;
        }

        [HttpPost]
        public async Task<IActionResult> Receive([FromBody] SensorData sensorData)
        {
            try
            {
                Console.WriteLine($"Daten empfangen");


                var result = await _supabaseClient
                   .From<SensorData>()
                   .Insert(sensorData);

                Console.WriteLine("Datensatz erfolgreich in Supabase gespeichert.");
                return Ok("Erfolgreich an Supabase gesendet.");
            }
            catch (Exception ex)
            {
                Console.WriteLine($"⚠️ Fehler beim Senden an Supabase: {ex.Message}");
                Console.WriteLine(ex.StackTrace);
                return StatusCode(500, $"Fehler beim Senden an Supabase: {ex.Message}");
            }
        }

        // 🔹 Optionaler Test-Endpoint: So kannst du im Browser prüfen, ob die API läuft
        [HttpGet("test")]
        public IActionResult Test()
        {
            return Ok("✅ Middleware-API läuft! Verwende POST /api/sensordata zum Senden von Daten.");
        }
    }
}
