using Microsoft.AspNetCore.Http.Features;
using Microsoft.OpenApi.Models;
using VideoAPI.Services;

var builder = WebApplication.CreateBuilder(args);

DotNetEnv.Env.Load(".env");

// ✅ CORS FIX
builder.Services.AddCors(options =>
{
    options.AddPolicy("AllowAll", policy =>
    {
        policy.SetIsOriginAllowed(_ => true)
              .AllowAnyHeader()
              .AllowAnyMethod()
              .AllowCredentials();
    });
});

builder.Services.AddControllers();
builder.Services.AddEndpointsApiExplorer();
builder.Services.AddSwaggerGen(c =>
{
    c.SwaggerDoc("v1", new OpenApiInfo { Title = "PlantUp Video API", Version = "v1" });
    c.CustomSchemaIds(x => x.FullName);
});

builder.Services.Configure<FormOptions>(options =>
{
    options.MultipartBodyLengthLimit = 200L * 1024L * 1024L;
});

builder.Services.AddSingleton(provider => new SupabaseService("social_media_schema"));
builder.Services.AddSingleton<VideoProcessor>();

var app = builder.Build();

// ✅ CORS aktivieren
app.UseCors("AllowAll");

if (app.Environment.IsDevelopment())
{
    app.UseSwagger();
    app.UseSwaggerUI();
}

app.UseHttpsRedirection();
app.MapControllers();
app.Run();