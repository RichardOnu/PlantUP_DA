namespace MIM_Server
{
    // This is the Controller class aka Controller Table in the database
    public class Microcontroller
    {
        public Microcontroller() { }

		private double light;
		public double Light
		{
			get { return light; }
			set { light = value; }
		}

		private double temperature;
		public double Temperature
        {
			get { return temperature; }
			set { temperature = value; }
		}

        private double humidity;
        public double Humidity
        {
            get { return humidity; }
            set { humidity = value; }
        }

        private double electrical_conductivity;
        public double Electrical_conductivity
        {
            get { return electrical_conductivity; }
            set { electrical_conductivity = value; }
        }


        public int user_id;
        public int User_id
        {
            get { return user_id; }
            set { user_id = value; }
        }

        public int id;
        public int ID
        {
            get { return id; }
            set { id = value; }
        }

        public int plant_id;
        public int Plant_id
        {
            get { return plant_id; }
            set { plant_id = value; }
        }


        public double battery;
        public double Battery
        {
            get { return battery; }
            set { battery = value; }
        }


        public double soil_Moisture;
        public double Soil_Moisture
        {
            get { return soil_Moisture; }
            set { soil_Moisture = value; }
        }
    }
}
