using Supabase;
using DotNetEnv;
using Supabase.Interfaces;

namespace VideoAPI.Services;

public class SupabaseService
{
    public Client Client { get; }

    public SupabaseService(string schema)
    {
        
        var url = Environment.GetEnvironmentVariable("SUPABASE_URL")
            ?? throw new Exception("SUPABASE_URL missing");
        var key = Environment.GetEnvironmentVariable("SUPABASE_ANON_KEY")
            ?? throw new Exception("SUPABASE_ANON_KEY missing");

        var options = new SupabaseOptions { Schema = schema };
        Client = new Client(url, key, options);

        Client.InitializeAsync().GetAwaiter().GetResult();
    }
}
