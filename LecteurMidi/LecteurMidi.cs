// Poune - Lecteur MIDI
// Lecteur d'images plein écran piloté par notes MIDI (canal 14 par défaut).
// Compilation : double-cliquer sur "Compiler.bat" (utilise le compilateur C# fourni avec Windows).
// Écrit en C# 5 pour rester compatible avec csc.exe du .NET Framework 4.x.

using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

namespace PouneLecteurMidi
{
    // ------------------------------------------------------------------
    // Réglages (fichier "Lecteur MIDI - reglages.ini" à côté de l'exe)
    // ------------------------------------------------------------------
    class Reglages
    {
        public string DossierImages = "images";
        public int Canal = 14;
        public string Port = "loopMIDI";
        public int NoteNoir = 0;
        public int DecalageNote = 0;
        public int FonduMs = 800;
        public int Ecran = 0; // 0 = automatique (premier écran secondaire)

        public static string Chemin
        {
            get { return Path.Combine(Application.StartupPath, "Lecteur MIDI - reglages.ini"); }
        }

        public static Reglages Charger()
        {
            Reglages r = new Reglages();
            if (!File.Exists(Chemin))
            {
                r.Enregistrer();
                return r;
            }
            foreach (string brute in File.ReadAllLines(Chemin, Encoding.UTF8))
            {
                string ligne = brute.Trim();
                if (ligne.Length == 0 || ligne.StartsWith("#") || ligne.StartsWith(";")) continue;
                int i = ligne.IndexOf('=');
                if (i < 0) continue;
                string cle = ligne.Substring(0, i).Trim().ToLowerInvariant();
                string val = ligne.Substring(i + 1).Trim();
                int n;
                switch (cle)
                {
                    case "dossier_images": r.DossierImages = val; break;
                    case "canal": if (int.TryParse(val, out n) && n >= 1 && n <= 16) r.Canal = n; break;
                    case "port": r.Port = val; break;
                    case "note_noir": if (int.TryParse(val, out n)) r.NoteNoir = n; break;
                    case "decalage_note": if (int.TryParse(val, out n)) r.DecalageNote = n; break;
                    case "fondu_ms": if (int.TryParse(val, out n) && n >= 0) r.FonduMs = n; break;
                    case "ecran": if (int.TryParse(val, out n) && n >= 0) r.Ecran = n; break;
                }
            }
            return r;
        }

        public void Enregistrer()
        {
            StringBuilder sb = new StringBuilder();
            sb.AppendLine("# Poune - Lecteur MIDI : reglages");
            sb.AppendLine("# Dossier des images (relatif a l'exe ou chemin complet)");
            sb.AppendLine("dossier_images=" + DossierImages);
            sb.AppendLine("# Canal MIDI ecoute (1 a 16)");
            sb.AppendLine("canal=" + Canal);
            sb.AppendLine("# Port MIDI ouvert au demarrage (une partie du nom suffit)");
            sb.AppendLine("port=" + Port);
            sb.AppendLine("# Note qui met l'ecran au noir (-1 pour desactiver)");
            sb.AppendLine("note_noir=" + NoteNoir);
            sb.AppendLine("# Image affichee = numero de note + decalage_note");
            sb.AppendLine("# (0 : note 1 -> image 01, note 2 -> image 02...)");
            sb.AppendLine("decalage_note=" + DecalageNote);
            sb.AppendLine("# Duree du fondu en millisecondes (0 = coupe franche)");
            sb.AppendLine("fondu_ms=" + FonduMs);
            sb.AppendLine("# Ecran de diffusion : 0 = automatique (2e ecran), sinon 1, 2, 3...");
            sb.AppendLine("ecran=" + Ecran);
            File.WriteAllText(Chemin, sb.ToString(), Encoding.UTF8);
        }

        public string DossierComplet
        {
            get
            {
                if (Path.IsPathRooted(DossierImages)) return DossierImages;
                return Path.Combine(Application.StartupPath, DossierImages);
            }
        }
    }

    // ------------------------------------------------------------------
    // Entrée MIDI via winmm.dll (aucune bibliothèque externe)
    // ------------------------------------------------------------------
    class EntreeMidi : IDisposable
    {
        delegate void MidiInProc(IntPtr hMidiIn, uint wMsg, IntPtr dwInstance, IntPtr dwParam1, IntPtr dwParam2);

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Auto)]
        struct MIDIINCAPS
        {
            public ushort wMid;
            public ushort wPid;
            public uint vDriverVersion;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
            public string szPname;
            public uint dwSupport;
        }

        [DllImport("winmm.dll")]
        static extern uint midiInGetNumDevs();
        [DllImport("winmm.dll", CharSet = CharSet.Auto)]
        static extern uint midiInGetDevCaps(UIntPtr uDeviceID, ref MIDIINCAPS caps, uint cbMidiInCaps);
        [DllImport("winmm.dll")]
        static extern uint midiInOpen(out IntPtr lphMidiIn, uint uDeviceID, MidiInProc dwCallback, IntPtr dwCallbackInstance, uint dwFlags);
        [DllImport("winmm.dll")]
        static extern uint midiInStart(IntPtr hMidiIn);
        [DllImport("winmm.dll")]
        static extern uint midiInStop(IntPtr hMidiIn);
        [DllImport("winmm.dll")]
        static extern uint midiInReset(IntPtr hMidiIn);
        [DllImport("winmm.dll")]
        static extern uint midiInClose(IntPtr hMidiIn);

        const uint CALLBACK_FUNCTION = 0x00030000;
        const uint MIM_DATA = 0x3C3;

        IntPtr handle = IntPtr.Zero;
        MidiInProc rappel; // conservé pour éviter le ramasse-miettes

        // canal (1-16), note, vélocité
        public event Action<int, int, int> NoteOn;

        public static List<string> ListerPorts()
        {
            List<string> ports = new List<string>();
            uint n = midiInGetNumDevs();
            for (uint i = 0; i < n; i++)
            {
                MIDIINCAPS caps = new MIDIINCAPS();
                if (midiInGetDevCaps(new UIntPtr(i), ref caps, (uint)Marshal.SizeOf(typeof(MIDIINCAPS))) == 0)
                    ports.Add(caps.szPname);
                else
                    ports.Add("Port " + i);
            }
            return ports;
        }

        public bool Ouvrir(int index)
        {
            Fermer();
            rappel = new MidiInProc(Recevoir);
            IntPtr h;
            uint res = midiInOpen(out h, (uint)index, rappel, IntPtr.Zero, CALLBACK_FUNCTION);
            if (res != 0) return false;
            handle = h;
            midiInStart(handle);
            return true;
        }

        public void Fermer()
        {
            if (handle != IntPtr.Zero)
            {
                midiInStop(handle);
                midiInReset(handle);
                midiInClose(handle);
                handle = IntPtr.Zero;
            }
        }

        public bool Ouvert { get { return handle != IntPtr.Zero; } }

        void Recevoir(IntPtr hMidiIn, uint wMsg, IntPtr dwInstance, IntPtr dwParam1, IntPtr dwParam2)
        {
            if (wMsg != MIM_DATA) return;
            long msg = dwParam1.ToInt64();
            int statut = (int)(msg & 0xFF);
            int d1 = (int)((msg >> 8) & 0x7F);
            int d2 = (int)((msg >> 16) & 0x7F);
            if ((statut & 0xF0) == 0x90 && d2 > 0)
            {
                Action<int, int, int> h = NoteOn;
                if (h != null) h((statut & 0x0F) + 1, d1, d2);
            }
        }

        public void Dispose() { Fermer(); }
    }

    // ------------------------------------------------------------------
    // Fenêtre de diffusion (vidéoprojecteur)
    // ------------------------------------------------------------------
    class FenetreDiffusion : Form
    {
        Bitmap actuelle;   // image visée (null = noir)
        Bitmap precedente; // image qui s'efface
        float progression = 1f;
        DateTime debutFondu;
        int dureeFondu = 800;
        System.Windows.Forms.Timer minuteur;
        bool pleinEcran;
        Rectangle ancienCadre;

        public FenetreDiffusion()
        {
            Text = "Poune - Diffusion";
            BackColor = Color.Black;
            DoubleBuffered = true;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer, true);
            KeyPreview = true;
            StartPosition = FormStartPosition.Manual;
            minuteur = new System.Windows.Forms.Timer();
            minuteur.Interval = 15;
            minuteur.Tick += delegate
            {
                double ms = (DateTime.Now - debutFondu).TotalMilliseconds;
                progression = dureeFondu <= 0 ? 1f : (float)Math.Min(1.0, ms / dureeFondu);
                if (progression >= 1f)
                {
                    minuteur.Stop();
                    precedente = null;
                }
                Invalidate();
            };
            DoubleClick += delegate { BasculerPleinEcran(); };
        }

        public void Placer(int numeroEcran)
        {
            Screen[] ecrans = Screen.AllScreens;
            Screen cible = null;
            if (numeroEcran >= 1 && numeroEcran <= ecrans.Length) cible = ecrans[numeroEcran - 1];
            if (cible == null)
                foreach (Screen s in ecrans) if (!s.Primary) { cible = s; break; }
            if (cible == null)
            {
                // Un seul écran : fenêtre classique, F11 / double-clic pour le plein écran
                FormBorderStyle = FormBorderStyle.Sizable;
                Bounds = new Rectangle(Screen.PrimaryScreen.WorkingArea.Left + 80, Screen.PrimaryScreen.WorkingArea.Top + 80, 960, 540);
                pleinEcran = false;
            }
            else
            {
                FormBorderStyle = FormBorderStyle.None;
                Bounds = cible.Bounds;
                pleinEcran = true;
                TopMost = true;
            }
        }

        public void BasculerPleinEcran()
        {
            if (pleinEcran)
            {
                FormBorderStyle = FormBorderStyle.Sizable;
                TopMost = false;
                Bounds = ancienCadre.IsEmpty ? new Rectangle(100, 100, 960, 540) : ancienCadre;
                pleinEcran = false;
            }
            else
            {
                ancienCadre = Bounds;
                Screen s = Screen.FromControl(this);
                FormBorderStyle = FormBorderStyle.None;
                Bounds = s.Bounds;
                TopMost = true;
                pleinEcran = true;
            }
            Invalidate();
        }

        public Size TailleCible { get { return ClientSize; } }

        public void Afficher(Bitmap image, int fonduMs)
        {
            // L'image en cours (ou son état à mi-fondu) devient la "précédente"
            precedente = actuelle;
            actuelle = image;
            dureeFondu = fonduMs;
            debutFondu = DateTime.Now;
            progression = fonduMs <= 0 ? 1f : 0f;
            if (fonduMs <= 0) { precedente = null; Invalidate(); return; }
            minuteur.Start();
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.Clear(Color.Black);
            g.InterpolationMode = InterpolationMode.Low;
            if (precedente != null && progression < 1f) Dessiner(g, precedente, 1f - progression);
            if (actuelle != null) Dessiner(g, actuelle, progression);
        }

        void Dessiner(Graphics g, Bitmap img, float alpha)
        {
            if (alpha <= 0f) return;
            Rectangle cadre = Ajuster(img.Size, ClientSize);
            if (alpha >= 0.999f)
            {
                g.DrawImage(img, cadre);
                return;
            }
            ColorMatrix cm = new ColorMatrix();
            cm.Matrix33 = alpha;
            using (ImageAttributes ia = new ImageAttributes())
            {
                ia.SetColorMatrix(cm, ColorMatrixFlag.Default, ColorAdjustType.Bitmap);
                g.DrawImage(img, cadre, 0, 0, img.Width, img.Height, GraphicsUnit.Pixel, ia);
            }
        }

        public static Rectangle Ajuster(Size image, Size zone)
        {
            if (image.Width <= 0 || image.Height <= 0 || zone.Width <= 0 || zone.Height <= 0) return Rectangle.Empty;
            double r = Math.Min((double)zone.Width / image.Width, (double)zone.Height / image.Height);
            int w = (int)Math.Round(image.Width * r);
            int h = (int)Math.Round(image.Height * r);
            return new Rectangle((zone.Width - w) / 2, (zone.Height - h) / 2, w, h);
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            Invalidate();
        }
    }

    // ------------------------------------------------------------------
    // Une image du dossier
    // ------------------------------------------------------------------
    class Entree
    {
        public int Numero;
        public string Chemin;
        public string Nom;
        public override string ToString()
        {
            return Nom;
        }
    }

    // ------------------------------------------------------------------
    // Fenêtre de contrôle (écran principal)
    // ------------------------------------------------------------------
    class FenetreControle : Form
    {
        Reglages reglages;
        EntreeMidi midi = new EntreeMidi();
        FenetreDiffusion diffusion = new FenetreDiffusion();
        List<Entree> images = new List<Entree>();
        Dictionary<string, Bitmap> cache = new Dictionary<string, Bitmap>();
        object verrou = new object();
        Size tailleCache = Size.Empty;
        int indexCourant = -1;

        ComboBox listePorts = new ComboBox();
        Button boutonConnecter = new Button();
        Label etat = new Label();
        Label derniereNote = new Label();
        ListBox liste = new ListBox();
        Button boutonNoir = new Button();
        Button boutonPrec = new Button();
        Button boutonSuiv = new Button();
        Button boutonEcran = new Button();
        Button boutonRecharger = new Button();
        Label aide = new Label();
        PictureBox apercu = new PictureBox();

        public FenetreControle()
        {
            reglages = Reglages.Charger();
            Text = "Poune - Lecteur MIDI (canal " + reglages.Canal + ")";
            Size = new Size(980, 640);
            MinimumSize = new Size(760, 480);
            StartPosition = FormStartPosition.CenterScreen;
            KeyPreview = true;
            Font = new Font("Segoe UI", 9.5f);

            Label lp = new Label();
            lp.Text = "Entrée MIDI :";
            lp.AutoSize = true;
            lp.Location = new Point(12, 16);
            listePorts.DropDownStyle = ComboBoxStyle.DropDownList;
            listePorts.Location = new Point(105, 12);
            listePorts.Width = 260;
            boutonConnecter.Text = "Connecter";
            boutonConnecter.Location = new Point(372, 11);
            boutonConnecter.Width = 95;
            boutonConnecter.Click += delegate { Connecter(listePorts.SelectedIndex); };
            etat.AutoSize = true;
            etat.Location = new Point(478, 16);
            derniereNote.AutoSize = true;
            derniereNote.Location = new Point(12, 46);
            derniereNote.Font = new Font("Segoe UI", 11f, FontStyle.Bold);
            derniereNote.ForeColor = Color.DarkGreen;
            derniereNote.Text = "En attente de notes sur le canal " + reglages.Canal + "...";

            liste.Location = new Point(12, 78);
            liste.Size = new Size(430, 430);
            liste.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left;
            liste.IntegralHeight = false;
            liste.DoubleClick += delegate { if (liste.SelectedIndex >= 0) AfficherIndex(liste.SelectedIndex); };

            apercu.Location = new Point(455, 78);
            apercu.Size = new Size(500, 300);
            apercu.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            apercu.BackColor = Color.Black;
            apercu.SizeMode = PictureBoxSizeMode.Zoom;

            int y = 390;
            ConfigBouton(boutonPrec, "◀ Précédente", 455, y, delegate { AfficherIndex(Math.Max(0, indexCourant - 1)); });
            ConfigBouton(boutonSuiv, "Suivante ▶", 575, y, delegate { AfficherIndex(Math.Min(images.Count - 1, indexCourant + 1)); });
            ConfigBouton(boutonNoir, "Noir", 695, y, delegate { Noir(); });
            ConfigBouton(boutonEcran, "Plein écran", 815, y, delegate { diffusion.BasculerPleinEcran(); });
            ConfigBouton(boutonRecharger, "Recharger images", 455, y + 38, delegate { ChargerImages(); });
            boutonRecharger.Width = 140;

            aide.Location = new Point(455, y + 80);
            aide.Size = new Size(500, 120);
            aide.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            aide.ForeColor = Color.DimGray;

            Controls.AddRange(new Control[] { lp, listePorts, boutonConnecter, etat, derniereNote, liste, apercu,
                boutonPrec, boutonSuiv, boutonNoir, boutonEcran, boutonRecharger, aide });

            midi.NoteOn += SurNoteMidi;
            Load += delegate { Demarrer(); };
            FormClosing += delegate { midi.Dispose(); };
            KeyDown += Touches;
            diffusion.KeyDown += Touches;
            // Fermer la fenêtre de diffusion la masque seulement (bouton "Plein écran" ou F11 pour la retrouver)
            diffusion.FormClosing += delegate (object s, FormClosingEventArgs e)
            {
                if (e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; diffusion.Hide(); }
            };
            boutonEcran.Click += delegate { if (!diffusion.Visible) diffusion.Show(this); };
        }

        void ConfigBouton(Button b, string texte, int x, int y, EventHandler action)
        {
            b.Text = texte;
            b.Location = new Point(x, y);
            b.Size = new Size(112, 30);
            b.Click += action;
        }

        void Demarrer()
        {
            diffusion.Placer(reglages.Ecran);
            diffusion.Show(this);
            Activate();

            ChargerImages();

            List<string> ports = EntreeMidi.ListerPorts();
            listePorts.Items.Clear();
            foreach (string p in ports) listePorts.Items.Add(p);
            int choix = -1;
            for (int i = 0; i < ports.Count; i++)
                if (reglages.Port.Length > 0 && ports[i].IndexOf(reglages.Port, StringComparison.OrdinalIgnoreCase) >= 0) { choix = i; break; }
            if (ports.Count == 0)
            {
                etat.Text = "Aucune entrée MIDI trouvée (loopMIDI est-il lancé ?)";
                etat.ForeColor = Color.Firebrick;
            }
            else if (choix >= 0)
            {
                listePorts.SelectedIndex = choix;
                Connecter(choix);
            }
            else
            {
                listePorts.SelectedIndex = 0;
                etat.Text = "Port \"" + reglages.Port + "\" introuvable : choisissez une entrée";
                etat.ForeColor = Color.DarkOrange;
            }

            aide.Text = "Note " + (1 - reglages.DecalageNote) + " = image 01, note 2 = image 02... "
                + (reglages.NoteNoir >= 0 ? "Note " + reglages.NoteNoir + " = noir.\r\n" : "\r\n")
                + "Clavier : → / Espace suivante, ← précédente, B noir, F11 plein écran.\r\n"
                + "Double-clic dans la liste pour afficher une image.\r\n"
                + "Réglages : \"Lecteur MIDI - reglages.ini\" à côté de l'exe.";
        }

        void Connecter(int index)
        {
            if (index < 0) return;
            if (midi.Ouvrir(index))
            {
                etat.Text = "Connecté : " + listePorts.Items[index];
                etat.ForeColor = Color.DarkGreen;
            }
            else
            {
                etat.Text = "Impossible d'ouvrir ce port (déjà utilisé ?)";
                etat.ForeColor = Color.Firebrick;
            }
        }

        void ChargerImages()
        {
            images.Clear();
            liste.Items.Clear();
            lock (verrou) { cache.Clear(); }
            string dossier = reglages.DossierComplet;
            if (!Directory.Exists(dossier))
            {
                liste.Items.Add("Dossier introuvable : " + dossier);
                return;
            }
            Regex num = new Regex(@"^\s*(\d+)");
            List<string> fichiers = new List<string>(Directory.GetFiles(dossier));
            fichiers.Sort(StringComparer.OrdinalIgnoreCase);
            foreach (string f in fichiers)
            {
                string ext = Path.GetExtension(f).ToLowerInvariant();
                if (ext != ".jpg" && ext != ".jpeg" && ext != ".png" && ext != ".bmp" && ext != ".gif") continue;
                string nom = Path.GetFileNameWithoutExtension(f);
                Match m = num.Match(nom);
                Entree e = new Entree();
                e.Numero = m.Success ? int.Parse(m.Groups[1].Value) : -1;
                e.Chemin = f;
                int note = e.Numero >= 0 ? e.Numero - reglages.DecalageNote : -1;
                e.Nom = (note >= 0 && note <= 127 ? "note " + note.ToString().PadLeft(3) + "  " + NomNote(note) + "   " : "(sans note)   ") + nom;
                images.Add(e);
                liste.Items.Add(e);
            }
            // Préchargement en arrière-plan pour des fondus fluides
            Size cible = diffusion.TailleCible;
            tailleCache = cible;
            List<Entree> copie = new List<Entree>(images);
            Thread t = new Thread(delegate ()
            {
                foreach (Entree e in copie) Obtenir(e.Chemin, cible);
            });
            t.IsBackground = true;
            t.Start();
        }

        static string NomNote(int note)
        {
            string[] noms = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            return (noms[note % 12] + (note / 12 - 2)).PadRight(4);
        }

        Bitmap Obtenir(string chemin, Size cible)
        {
            string cle = chemin + "|" + cible.Width + "x" + cible.Height;
            lock (verrou)
            {
                Bitmap b;
                if (cache.TryGetValue(cle, out b)) return b;
            }
            Bitmap pret;
            try
            {
                using (FileStream fs = new FileStream(chemin, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                using (Image source = Image.FromStream(fs))
                {
                    Rectangle r = FenetreDiffusion.Ajuster(source.Size, cible);
                    int w = Math.Max(1, r.Width), h = Math.Max(1, r.Height);
                    pret = new Bitmap(w, h, PixelFormat.Format32bppPArgb);
                    using (Graphics g = Graphics.FromImage(pret))
                    {
                        g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                        g.DrawImage(source, 0, 0, w, h);
                    }
                }
            }
            catch
            {
                return null;
            }
            lock (verrou) { cache[cle] = pret; }
            return pret;
        }

        void SurNoteMidi(int canal, int note, int velocite)
        {
            // Appelé par le pilote MIDI : on repasse sur le fil de l'interface
            try
            {
                BeginInvoke(new Action(delegate { TraiterNote(canal, note, velocite); }));
            }
            catch { }
        }

        void TraiterNote(int canal, int note, int velocite)
        {
            if (canal != reglages.Canal)
            {
                derniereNote.Text = "Note " + note + " reçue sur le canal " + canal + " (ignorée, on écoute le canal " + reglages.Canal + ")";
                derniereNote.ForeColor = Color.DarkOrange;
                return;
            }
            derniereNote.ForeColor = Color.DarkGreen;
            if (note == reglages.NoteNoir)
            {
                derniereNote.Text = "Note " + note + " (" + NomNote(note).Trim() + ", canal " + canal + ") → noir";
                Noir();
                return;
            }
            int numero = note + reglages.DecalageNote;
            for (int i = 0; i < images.Count; i++)
            {
                if (images[i].Numero == numero)
                {
                    derniereNote.Text = "Note " + note + " (" + NomNote(note).Trim() + ", canal " + canal + ") → image " + numero.ToString("00");
                    AfficherIndex(i);
                    return;
                }
            }
            derniereNote.Text = "Note " + note + " (canal " + canal + ") : aucune image n° " + numero.ToString("00");
            derniereNote.ForeColor = Color.DarkOrange;
        }

        void AfficherIndex(int i)
        {
            if (i < 0 || i >= images.Count) return;
            Size cible = diffusion.TailleCible;
            if (cible != tailleCache)
            {
                lock (verrou) { cache.Clear(); }
                tailleCache = cible;
            }
            Bitmap b = Obtenir(images[i].Chemin, cible);
            if (b == null) return;
            indexCourant = i;
            liste.SelectedIndex = i;
            apercu.Image = b;
            diffusion.Afficher(b, reglages.FonduMs);
        }

        void Noir()
        {
            apercu.Image = null;
            diffusion.Afficher(null, reglages.FonduMs);
        }

        void Touches(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Right || e.KeyCode == Keys.Space)
            {
                AfficherIndex(Math.Min(images.Count - 1, indexCourant + 1));
                e.Handled = true; e.SuppressKeyPress = true;
            }
            else if (e.KeyCode == Keys.Left)
            {
                AfficherIndex(Math.Max(0, indexCourant - 1));
                e.Handled = true; e.SuppressKeyPress = true;
            }
            else if (e.KeyCode == Keys.B)
            {
                Noir();
                e.Handled = true;
            }
            else if (e.KeyCode == Keys.F11)
            {
                diffusion.BasculerPleinEcran();
                e.Handled = true;
            }
        }
    }

    static class Programme
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new FenetreControle());
        }
    }
}
