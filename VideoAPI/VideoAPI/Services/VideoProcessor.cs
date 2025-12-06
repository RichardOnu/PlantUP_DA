using System.Diagnostics;

namespace VideoAPI.Services;

public class VideoProcessor
{
    private readonly string _ffmpegPath;

    public VideoProcessor()
    {
        _ffmpegPath = Environment.GetEnvironmentVariable("FFMPEG_PATH") ?? "ffmpeg";
    }

    /// Komprimiert MP4 auf H.264/AAC, max 720p, CRF 28; gibt Pfad zur neuen Tempdatei zurück.
    public async Task<string> CompressAsync(string inputPath)
    {
        Console.WriteLine($"FFmpeg compression started for: {inputPath}");

        var outputPath = Path.ChangeExtension(Path.GetTempFileName(), ".mp4");
        Console.WriteLine($"Output path: {outputPath}");

        var args =
        $"-i \"{inputPath}\" " +
        "-c:v libx264 -crf 28 -preset veryfast " +
        "-vf \"scale='min(1920,iw)':'min(1080,ih)':force_original_aspect_ratio=decrease:force_divisible_by=2\" " +
        "-c:a aac -b:a 96k -movflags +faststart " +
        $"\"{outputPath}\" -y";

        Console.WriteLine($"FFmpeg command: {_ffmpegPath} {args}");

        var psi = new ProcessStartInfo(_ffmpegPath, args)
        {
            RedirectStandardError = true,
            UseShellExecute = false,
            CreateNoWindow = true
        };

        using var proc = Process.Start(psi)!;
        var err = await proc.StandardError.ReadToEndAsync();
        await proc.WaitForExitAsync();

        Console.WriteLine($"FFmpeg exit code: {proc.ExitCode}");

        if (proc.ExitCode != 0)
        {
            Console.WriteLine($"FFmpeg error: {err}");
            throw new Exception("FFmpeg failed: " + err);
        }

        Console.WriteLine("FFmpeg compression successful");
        return outputPath;
    }
}