using Microsoft.AspNetCore.Mvc;

namespace MIM_Server.Controllers
{
    [ApiController]
    [Route("api/[controller]")]
    public class MicrocontrollerController : ControllerBase
    {
        // Temporäre Liste zum Speichern von Einträgen (nur zu Testzwecken)
        private static List<Microcontroller> microcontrollers = new List<Microcontroller>();

        // GET /api/microcontroller
        [HttpGet]
        public IActionResult GetAll()
        {
            // Gibt alle gespeicherten Microcontroller-Daten zurück
            return Ok(microcontrollers);
        }

        // POST /api/microcontroller
        [HttpPost]
        public IActionResult Post([FromBody] Microcontroller data)
        {
            if (data == null)
                return BadRequest("No data provided.");

            // Füge das neue Objekt zur Liste hinzu (später speichern wir hier in Supabase)
            microcontrollers.Add(data);
            Console.WriteLine("Received data:" + data);
            // Bestätigung ausgeben
            return Ok(new
            {
                message = "Data received successfully!",
                received = data
            });
        }
    }
}
