using DotNetEnv; 
using MQTTnet;
using MQTTnet.Protocol;
using Supabase;
using Supabase.Interfaces;
using Supabase.Postgrest.Attributes;
using Supabase.Postgrest.Models;
using System.Buffers;
using System.Text;
using System.Text.Json;
using static System.Runtime.InteropServices.JavaScript.JSType;


class Program
{
    static List<object> dataBuffer = new();
    private static Client supabaseClient = null!;

    [Table("Controllers")]
    public class SensorData : BaseModel
    {
        [PrimaryKey("id", false)]
        [Column("id")] public Guid Id { get; set; }
        [Column("light")] public double Light { get; set; }
        [Column("temperature")] public double Temperature { get; set; }
        [Column("humidity")] public double Humidity { get; set; }
        [Column("soil_moisture")] public double SoilMoisture { get; set; }
        [Column("electrical_conductivity")] public double ElectricalConductivity { get; set; }
        [Column("user_id")] public Guid UserId { get; set; }
        [Column("plant_id")] public Guid PlantId { get; set; }
    }

    static async Task Main()
    {
        DotNetEnv.Env.Load("../../../.env");
        //mosquitto_pub -h localhost -p 1883 -t plantup/sensor -m "{\"user_id\":\"939ad4a0-7ded-4155-a990-5b4ea946d14f\",\"plant_id\":\"ae85c3b5-7075-4fd7-a209-19bb8ca5e873\",\"light\":351.5,\"temperature\":24.6,\"humidity\":55.8,\"soil_moisture\":45.0,\"electrical_conductivity\":2.3}"

        // 🔹 Supabase vorbereiten
        string supabaseUrl = Environment.GetEnvironmentVariable("SUPABASE_URL")!;
        string supabaseKey = Environment.GetEnvironmentVariable("SUPABASE_KEY")!;

       
        var options = new SupabaseOptions { Schema = "microcontroller_schema" };
        supabaseClient = new Client(supabaseUrl, supabaseKey, options);
        await supabaseClient.InitializeAsync();
        Console.WriteLine("Mit Supabase verbunden!");

        // 1️⃣ Factory und Client erstellen
        var mqttFactory = new MqttClientFactory();
        using var mqttClient = mqttFactory.CreateMqttClient();

        // 2️⃣ Optionen konfigurieren (Mosquitto läuft lokal)
        var mqttClientOptions = new MqttClientOptionsBuilder()
            .WithTcpServer("localhost", 1883)
            .WithClientId("PlantUpClient_" + Guid.NewGuid())
            .WithCleanSession()
            .Build();

        //3️⃣ Nachrichtenempfang einrichten
        mqttClient.ApplicationMessageReceivedAsync += async e =>
        {           
            try
            {
                // Decode MQTT payload
                string jsonString = Encoding.UTF8.GetString(e.ApplicationMessage.Payload.ToArray());
                Console.WriteLine($"Nachricht empfangen:\nTopic: {e.ApplicationMessage.Topic}\nPayload: {jsonString}");

                // Deserialize JSON into dynamic object
                var payload = JsonSerializer.Deserialize<JsonElement>(jsonString);

                // Create structured object (like JS dataBuffer.push({...}))
                var entry = new SensorData
                {
                    UserId = Guid.Parse(payload.GetProperty("user_id").GetString()!),
                    Light = payload.GetProperty("light").GetDouble(),
                    Temperature = payload.GetProperty("temperature").GetDouble(),
                    SoilMoisture = payload.GetProperty("soil_moisture").GetDouble(),
                    Humidity = payload.GetProperty("humidity").GetDouble(),
                    ElectricalConductivity = payload.GetProperty("electrical_conductivity").GetDouble(),
                    PlantId = Guid.Parse(payload.GetProperty("plant_id").GetString()!)
                };

                dataBuffer.Add(entry);
                Console.WriteLine("Sende an Supabase...");

                // Direkt an Supabase schicken:
                var result = await supabaseClient
                    .From<SensorData>() 
                    .Insert(entry);


                Console.WriteLine("Erfolgreich in Supabase gespeichert!");
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Fehler beim Verarbeiten der Nachricht: {ex.Message}");
            }
        };      

        // 4️⃣ Verbinden mit dem Broker
        Console.WriteLine(" Verbinde mit Mosquitto...");
        var response = await mqttClient.ConnectAsync(mqttClientOptions, CancellationToken.None);
        Console.WriteLine($"Verbunden! Ergebnis: {response.ResultCode}");


        // 5️⃣ Topic abonnieren
        var topic = "plantup/sensor";
        await mqttClient.SubscribeAsync(
            mqttFactory.CreateSubscribeOptionsBuilder()
                .WithTopicFilter(f => f.WithTopic(topic))
                .Build(),
            CancellationToken.None);


        //// 7️⃣ Sauber trennen
        Console.ReadLine();
        await mqttClient.DisconnectAsync();

    }
}
