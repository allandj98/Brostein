using System;
using System.IO;
using System.Security.Cryptography;

// Shared by the Windows bootstrap and the route downloader. Sign the exact
// bytes served, including any UTF-8 BOM and line endings. No dynamic keys.
public static class Trust
{
    public static bool Verify(byte[] bytes, string base64Signature, string publicKeyXml)
    {
        if (bytes == null || String.IsNullOrWhiteSpace(publicKeyXml) ||
            String.IsNullOrWhiteSpace(base64Signature) || base64Signature.Length > 4096) return false;
        try
        {
            using (var key = new RSACryptoServiceProvider(new CspParameters(24) {
                Flags = CspProviderFlags.CreateEphemeralKey }))
            {
                key.PersistKeyInCsp = false;
                key.FromXmlString(publicKeyXml);
                return key.PublicOnly && key.KeySize >= 2048 &&
                    key.VerifyData(bytes, "SHA256", Convert.FromBase64String(base64Signature));
            }
        }
        catch (CryptographicException) { return false; }
        catch (ArgumentException) { return false; }
        catch (FormatException) { return false; }
    }

    // Keep updater, installer and uninstaller mutually exclusive for the
    // same installation. Independent QA installations may run concurrently.
    public static string GateName(string app)
    {
        string id=Path.GetFullPath(app).TrimEnd('\\','/').ToUpperInvariant();
        using (var sha=SHA256.Create())
            return @"Local\DRIV.Setup." + BitConverter.ToString(sha.ComputeHash(System.Text.Encoding.UTF8.GetBytes(id)));
    }

    public static string Hash(string file)
    {
        using (var stream = File.OpenRead(file))
        using (var algorithm = SHA256.Create())
            return BitConverter.ToString(algorithm.ComputeHash(stream)).Replace("-", "").ToLowerInvariant();
    }
}
