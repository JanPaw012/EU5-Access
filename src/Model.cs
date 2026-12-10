using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Web.Script.Serialization;

namespace EU5Access {
    public sealed class Entry {
        public string Area { get; set; }
        public string Label { get; set; }
        public string Details { get; set; }
        public string Evidence { get; set; }
        public override string ToString() { return Label; }
    }
    public sealed class Report {
        public VisibilitySnapshot Visibility { get; set; }
        public SceneTreeSnapshot SceneTree { get; set; }
        public WindowVisibilitySnapshot WindowVisibility { get; set; }
        public WindowLayerStateSnapshot WindowLayerStates { get; set; }
        public MenuButtonsSnapshot MenuButtons { get; set; }
        public MenuButtonStateSnapshot MenuButtonStates { get; set; }
        public MenuWindowContextSnapshot MenuWindowContext { get; set; }
        public string ProbeVersion { get; set; }
        public string CreatedUtc { get; set; }
        public string Mode { get; set; }
        public string Summary { get; set; }
        public bool Complete { get; set; }
        public List<string> Notes { get; set; }
        public List<Entry> Entries { get; set; }
        public Report() {
            ProbeVersion = "0.6.4";
            CreatedUtc = DateTime.UtcNow.ToString("o");
            Notes = new List<string>(); Entries = new List<Entry>(); Complete = true;
        }
        public void Add(string area, string label, string details, string evidence) {
            Entries.Add(new Entry { Area = area, Label = label, Details = details, Evidence = evidence });
        }
    }
    public static class Reports {
        public static JavaScriptSerializer Serializer() { return new JavaScriptSerializer { MaxJsonLength = 32000000 }; }
        public static void Save(Report report, string path) {
            Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path)));
            string temporary = path + ".writing";
            File.WriteAllText(temporary, Serializer().Serialize(report), new UTF8Encoding(false));
            if (File.Exists(path)) File.Replace(temporary, path, null);
            else File.Move(temporary, path);
        }
        public static Report Load(string path) { return Serializer().Deserialize<Report>(File.ReadAllText(path, Encoding.UTF8)); }
    }
}
