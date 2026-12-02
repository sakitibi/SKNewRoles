using System.Text.Json.Serialization;

namespace SKNewRoles2.SessionManagerSystem
{
    public class SupabaseUser
    {
        [JsonPropertyName("id")]
        public string Id { get; set; }

        [JsonPropertyName("email")]
        public string Email { get; set; }
    }

    public class UserInfo
    {
        [JsonPropertyName("id")]
        public string Id { get; set; }

        [JsonPropertyName("email")]
        public string Email { get; set; }

        [JsonPropertyName("raw_user_meta_data")]
        public UserMetadata UserMetadata { get; set; }

        [JsonIgnore]
        public string UserName 
        { 
            get => UserMetadata?.Username; 
            set 
            { 
                UserMetadata ??= new(); 
                UserMetadata.Username = value; 
            } 
        }
    }

    public class UserMetadata
    {
        [JsonPropertyName("username")]
        public string Username { get; set; }
    }

    public class SessionData
    {
        [JsonPropertyName("access_token")]
        public string AccessToken { get; set; }

        [JsonPropertyName("refresh_token")]
        public string RefreshToken { get; set; }

        [JsonPropertyName("token_type")]
        public string TokenType { get; set; }

        [JsonPropertyName("expires_in")]
        public int ExpiresIn { get; set; }

        [JsonPropertyName("user")]
        public UserInfo User { get; set; } = new UserInfo();
    }

    public class AppLinkRecord
    {
        [JsonPropertyName("code")]
        public string Code { get; set; }

        [JsonPropertyName("access_token")]
        public string AccessToken { get; set; }

        [JsonPropertyName("refresh_token")]
        public string RefreshToken { get; set; }

        [JsonPropertyName("user_id")]
        public string UserId { get; set; }

        [JsonPropertyName("app_name")]
        public string AppName { get; set; }
    }
}