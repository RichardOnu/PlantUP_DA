using Supabase;

var builder = WebApplication.CreateBuilder(args);


DotNetEnv.Env.Load();

// 🔹 Supabase-Client global registrieren
builder.Services.AddSingleton<Client>(sp =>
{
    string url = Environment.GetEnvironmentVariable("SUPABASE_URL")!;
    string key = Environment.GetEnvironmentVariable("SUPABASE_KEY")!;
    var client = new Client(url, key);
    client.InitializeAsync().Wait(); 
    return client;
});


builder.Services.AddControllers();

var app = builder.Build();

app.MapControllers();

app.Run();
