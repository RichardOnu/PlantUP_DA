using Microsoft.AspNetCore.Mvc;
using VideoAPI.Services;
using Supabase.Postgrest;
using System.Net.Http.Headers;
using Supabase.Postgrest.Attributes;
using Supabase.Postgrest.Models;
using Supabase.Gotrue;

namespace VideoAPI.Controllers;

[ApiController]
[Route("api/[controller]")]
public class VideosController : ControllerBase
{
    private readonly SupabaseService _sb;
    private readonly VideoProcessor _processor;
    private readonly ILogger<VideosController> _logger;

    public VideosController(SupabaseService sb, VideoProcessor processor, ILogger<VideosController> logger)
    {
        _sb = sb;
        _processor = processor;
        _logger = logger;
    }

    public class VideoUploadModel
    {
        public IFormFile Video { get; set; }
        public string? Caption { get; set; }
        public string? Category { get; set; }
    }

    [HttpPost]
    [RequestSizeLimit(200_000_000)]
    [Consumes("multipart/form-data")]
    public async Task<IActionResult> Upload([FromForm] VideoUploadModel model)
    {
        _logger.LogInformation("Video upload started");

        // ✅ Token Validation
        var token = GetTokenFromHeader();
        if (string.IsNullOrEmpty(token))
        {
            return Unauthorized(new { error = "Please provide an authentication token" });
        }

        // ✅ File Validation
        if (model.Video == null || model.Video.Length == 0)
        {
            return BadRequest(new { error = "No video file provided" });
        }

        if (model.Video.ContentType != "video/mp4" && !model.Video.FileName.EndsWith(".mp4", StringComparison.OrdinalIgnoreCase))
        {
            return BadRequest(new { error = "Only MP4 files are allowed" });
        }

        string tempIn = null;
        string tempOut = null;

        try
        {
            // ✅ User Authentication
            _logger.LogInformation("Authenticating user...");
            var user = await _sb.Client.Auth.GetUser(token);

            if (user == null)
            {
                return Unauthorized(new { error = "Invalid token - please login again" });
            }

            var userId = user.Id;
            _logger.LogInformation("User authenticated: {UserId}", userId);

            // ✅ Create temp file
            tempIn = Path.Combine(Path.GetTempPath(), Guid.NewGuid() + ".mp4");
            _logger.LogInformation("Creating temp file: {TempPath}", tempIn);

            await using (var fs = System.IO.File.Create(tempIn))
            {
                await model.Video.CopyToAsync(fs);
            }

            // ✅ Video Processing
            _logger.LogInformation("Starting video compression...");
            tempOut = await _processor.CompressAsync(tempIn);
            _logger.LogInformation("Compression completed: {OutputPath}", tempOut);

            // ✅ Upload to Supabase Storage
            _logger.LogInformation("Uploading to Supabase Storage...");
            var remoteName = $"{Guid.NewGuid()}.mp4";
            var publicUrl = await UploadToSupabaseStorage(tempOut, remoteName, token, userId);
            _logger.LogInformation("Storage upload completed: {Url}", publicUrl);

            // ✅ Database Insert (Einfach und klar)
            _logger.LogInformation("Saving post to database...");

            try
            {
                var post = new Post
                {
                    UserId = Guid.Parse(userId),
                    MediaUrl = publicUrl,
                    Caption = model.Caption ?? "",
                    Type = "video",
                    Likes = 0,
                    Shares = 0,
                    CommentsCount = 0,
                    Category = model.Category ?? "",
                };

                var result = await _sb.Client.From<Post>().Insert(post);

                if (result.Models?.Count > 0)
                {
                    _logger.LogInformation($"🔍 DEBUG - First inserted post MediaUrl: {result.Models[0].MediaUrl}");
                }
                _logger.LogInformation("Database save completed");
            }
            catch (Exception dbEx)
            {
                _logger.LogWarning("Database save failed, but video upload was successful: {Message}", dbEx.Message);
                // Continue - the video is already in storage
            }

            return Ok(new
            {
                url = publicUrl,
                userId = userId,
                message = "Video uploaded successfully",
                fileSize = model.Video.Length
            });
        }
        catch (Exception ex)
        {
            _logger.LogError(ex, "Video upload failed");
            return StatusCode(500, new
            {
                error = "Video upload failed",
                details = ex.Message
            });
        }
        finally
        {
            // ✅ Cleanup
            TryDelete(tempIn);
            TryDelete(tempOut);
            _logger.LogInformation("Temp files cleaned up");
        }
    }

    private string GetTokenFromHeader()
    {
        try
        {
            var authHeader = Request.Headers["Authorization"].ToString();
            if (!string.IsNullOrEmpty(authHeader) && authHeader.StartsWith("Bearer "))
            {
                return authHeader.Substring(7);
            }
            return null;
        }
        catch (Exception ex)
        {
            _logger.LogError(ex, "Error reading authorization header");
            return null;
        }
    }

    private async Task<string> UploadToSupabaseStorage(string filePath, string fileName, string userToken, string userId)
    {
        var supabaseUrl = Environment.GetEnvironmentVariable("SUPABASE_URL");
        var bucketName = "post-media";

        // ✅ Korrekte URL-Bereinigung
        var baseUrl = supabaseUrl?.TrimEnd('/') ?? throw new Exception("SUPABASE_URL is not set");
        var userFolderPath = $"{userId}/{fileName}";

        // ✅ Korrekte Upload URL
        var uploadUrl = $"{baseUrl}/storage/v1/object/{bucketName}/{userFolderPath}";

        _logger.LogInformation($"🔍 DEBUG - Upload URL: {uploadUrl}"); // ✅ Debug

        using var http = new HttpClient();
        http.DefaultRequestHeaders.Authorization = new AuthenticationHeaderValue("Bearer", userToken);

        await using var fileStream = System.IO.File.OpenRead(filePath);
        using var content = new StreamContent(fileStream);
        content.Headers.ContentType = new MediaTypeHeaderValue("video/mp4");

        var response = await http.PostAsync(uploadUrl, content);

        if (!response.IsSuccessStatusCode)
        {
            var error = await response.Content.ReadAsStringAsync();
            throw new Exception($"Storage upload failed ({response.StatusCode}): {error}");
        }

        // ✅ Korrekte Public URL ohne doppelten Slash
        var publicUrl = $"{baseUrl}/storage/v1/object/public/{bucketName}/{userFolderPath}";
        _logger.LogInformation($"🔍 DEBUG - Final Public URL: {publicUrl}"); // ✅ Debug
        return publicUrl;
    }

    [HttpGet]
    public async Task<IActionResult> GetRandomVideos([FromQuery] string? category = null)
    {
        try
        {
            var token = GetTokenFromHeader();
            if (string.IsNullOrEmpty(token))
            {
                return Unauthorized(new { error = "Please provide an authentication token" });
            }

            _logger.LogInformation("Authenticating user...");
            var user = await _sb.Client.Auth.GetUser(token);

            if (user == null)
            {
                return Unauthorized(new { error = "Invalid token - please login again" });
            }
            
            // ✅ Hole ALLE Videos und wähle dann zufällig aus
            var query = _sb.Client.From<Post>()
                .Where(x => x.Type == "video");

            if (!string.IsNullOrEmpty(category))
            {
                query = query.Where(x => x.Category == category);
            }

            var allVideos = await query.Get();

            // ✅ Zufällige 3 Videos auswählen
            var random = new Random();
            var randomVideos = allVideos.Models
                .OrderBy(x => random.Next())
                .Take(3)
                .ToList();

            // ✅ Signed URLs erstellen
            var videoDtos = new List<VideoDto>();

            foreach (var video in randomVideos)
            {
                var userClient = new SupabaseService("user_schema").Client;

                var userResult = await userClient.From<User>()
                .Filter("id", Supabase.Postgrest.Constants.Operator.Equals, video.UserId.ToString())
                .Get();

                var userAusUserTabelle = userResult.Models.FirstOrDefault();


                var signedUrl = await CreateSignedUrl(video.MediaUrl);

                videoDtos.Add(new VideoDto
                {
                    Id = video.Id,
                    MediaUrl = signedUrl,
                    Caption = video.Caption,
                    Category = video.Category,
                    Likes = video.Likes,
                    Shares = video.Shares,
                    CommentsCount = video.CommentsCount,
                    Username = userAusUserTabelle?.Username ?? user?.Email ?? "Unknown User",
                });
            }

            return Ok(new { videos = videoDtos });
        }
        catch (Exception ex)
        {
            _logger.LogError(ex, "Error fetching videos");
            return StatusCode(500, new { error = "Failed to fetch videos" });
        }
    }

    // ✅ Signed URL für private Videos erstellen
    private async Task<string> CreateSignedUrl(string mediaUrl)
    {
        try
        {
            // Extrahiere den Dateipfad aus der URL
            var baseUrl = Environment.GetEnvironmentVariable("SUPABASE_URL");
            var prefix = $"{baseUrl}/storage/v1/object/public/post-media/";

            if (mediaUrl.StartsWith(prefix))
            {
                var filePath = mediaUrl.Substring(prefix.Length);

                // Erstelle eine Signed URL die 1 Stunde gültig ist
                var signedUrl = await _sb.Client.Storage
                    .From("post-media")
                    .CreateSignedUrl(filePath, 3600); // 1 Stunde Gültigkeit

                return signedUrl ?? mediaUrl; // ✅ Direkt den string zurückgeben
            }

            return mediaUrl;
        }
        catch (Exception ex)
        {
            _logger.LogWarning($"Could not create signed URL: {ex.Message}");
            return mediaUrl; // Fallback zur original URL
        }
    }

    // ✅ DTO Klasse ohne Supabase-Attribute
    public class VideoDto
    {
        public Guid? Id { get; set; }
        public string MediaUrl { get; set; } = string.Empty;
        public string Caption { get; set; } = string.Empty;
        public string Category { get; set; } = string.Empty;
        public int Likes { get; set; }
        public int Shares { get; set; }
        public int CommentsCount { get; set; }
        public string Username { get; set; } = string.Empty; // ✅ Neu
    }

    private static void TryDelete(string path)
    {
        try
        {
            if (!string.IsNullOrWhiteSpace(path) && System.IO.File.Exists(path))
            {
                System.IO.File.Delete(path);
            }
        }
        catch (Exception ex)
        {
            // Log warning but don't throw - cleanup errors shouldn't break the request
            Console.WriteLine($"Could not delete {path}: {ex.Message}");
        }
    }

    [Table("Posts")]
    public class Post : BaseModel
    {
        [PrimaryKey("id", false)]
        public Guid? Id { get; set; }

        [Column("user_id")]
        public Guid? UserId { get; set; }

        [Column("media_url")]
        public string MediaUrl { get; set; } = string.Empty;

        [Column("caption")]
        public string Caption { get; set; } = string.Empty;

        [Column("type")]
        public string Type { get; set; } = "video";

        [Column("likes")]
        public int Likes { get; set; } = 0;

        [Column("shares")]
        public int Shares { get; set; } = 0;

        [Column("comments_count")]
        public int CommentsCount { get; set; } = 0;

        [Column("category")]
        public string Category { get; set; }
    }

    [Table("Users")] // ✅ Schema angeben
    public class User : BaseModel
    {
        [PrimaryKey("id", false)]
        public string Id { get; set; }

        [Column("username")]
        public string Username { get; set; }
    }
}