using Supabase.Postgrest.Attributes;
using Supabase.Postgrest.Models;

namespace MiddlewareClient.Models
{
    [Table("\"microcontroller_schema\".\"Controllers\"")]
    public class SensorData : BaseModel
    {
        [PrimaryKey("id", false)]
        [Column("id")]
        public Guid Id { get; set; }

        [Column("light")] public double Light { get; set; }
        [Column("temperature")] public double Temperature { get; set; }
        [Column("humidity")] public double Humidity { get; set; }
        [Column("electrical_conductivity")] public double ElectricalConductivity { get; set; }
        [Column("soil_moisture")] public double SoilMoisture { get; set; }

        [Column("user_id")] public Guid UserId { get; set; }
        [Column("plant_id")] public Guid PlantId { get; set; }

        [Column("time")] public DateTime? Time { get; set; }
        [Column("created_at")] public DateTime? CreatedAt { get; set; }
    }
}
