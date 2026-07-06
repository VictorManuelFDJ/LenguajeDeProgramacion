using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Navigation;
using System.Windows.Shapes;
using Microsoft.Win32;
using System.Diagnostics;

namespace InterfazCompilador
{
    public partial class MainWindow : Window
    {
        private string rutaArchivoActual = "";
        private bool consolaExpandida = true; 

        public MainWindow()
        {
            InitializeComponent();
        }

        private void BtnToggleConsola_Click(object sender, RoutedEventArgs e)
        {
            if (consolaExpandida)
            {
                
                colConsola.Width = new GridLength(0); 
                bordeConsola.Visibility = Visibility.Collapsed;
                
                
                btnToggleConsola.Foreground = new SolidColorBrush((Color)ColorConverter.ConvertFromString("#9AA0A6")); 
            }
            else
            {
                
                colConsola.Width = new GridLength(340); 
                bordeConsola.Visibility = Visibility.Visible;
                
                
                btnToggleConsola.Foreground = new SolidColorBrush((Color)ColorConverter.ConvertFromString("#0A84FF")); 
            }
            
            consolaExpandida = !consolaExpandida;
        }

        private void ActualizarNombresEnInterfaz(string rutaArchivo)
        {
            string nombreArchivo = System.IO.Path.GetFileName(rutaArchivo);
            txtNombreArchivoTab.Text = nombreArchivo;
            itemArchivoAbierto.Header = nombreArchivo;
            itemArchivoAbierto.Foreground = new SolidColorBrush((Color)ColorConverter.ConvertFromString("#D4D4D4"));
        }

        private void BtnAbrir_Click(object sender, RoutedEventArgs e)
        {
            OpenFileDialog openFileDialog = new OpenFileDialog();
            openFileDialog.Filter = "Archivos Java (*.java)|*.java|Archivos C (*.c;*.cpp)|*.c;*.cpp|Todos los archivos (*.*)|*.*";
            
            if (openFileDialog.ShowDialog() == true)
            {
                rutaArchivoActual = openFileDialog.FileName;
                txtCodigoEditor.Text = File.ReadAllText(rutaArchivoActual);
                ActualizarNombresEnInterfaz(rutaArchivoActual);
                txtConsola.Text = $"Archivo cargado: {System.IO.Path.GetFileName(rutaArchivoActual)}\n>_ ";
            }
        }

        private void BtnGuardar_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(rutaArchivoActual))
            {
                SaveFileDialog saveFileDialog = new SaveFileDialog();
                saveFileDialog.Filter = "Archivos Java (*.java)|*.java|Todos los archivos (*.*)|*.*";
                
                if (saveFileDialog.ShowDialog() == true)
                {
                    rutaArchivoActual = saveFileDialog.FileName;
                    File.WriteAllText(rutaArchivoActual, txtCodigoEditor.Text);
                    ActualizarNombresEnInterfaz(rutaArchivoActual);
                    txtConsola.Text = $"Archivo guardado en: {rutaArchivoActual}\n>_ ";
                }
            }
            else 
            {
                File.WriteAllText(rutaArchivoActual, txtCodigoEditor.Text);
                txtConsola.Text = $"Cambios guardados.\n>_ ";
            }
        }

        private void BtnCompilar_Click(object sender, RoutedEventArgs e)
{
    if (!consolaExpandida) 
    {
        BtnToggleConsola_Click(null, null);
    }

    txtConsola.Text = "Enviando código al motor de C++...\n";
    string codigoEditor = txtCodigoEditor.Text;

    if (string.IsNullOrWhiteSpace(codigoEditor))
    {
        txtConsola.Text += "\nEl editor está vacío. Escriba código Java.";
        return;
    }

    string tempFile = System.IO.Path.Combine(System.IO.Path.GetTempPath(), "temp_java_code.txt");
    File.WriteAllText(tempFile, codigoEditor);

    try
    {
        ProcessStartInfo startInfo = new ProcessStartInfo();

        startInfo.FileName = "AnalizadorCPP.exe"; 
        startInfo.Arguments = $"\"{tempFile}\"";
        
        startInfo.UseShellExecute = false; 
        startInfo.RedirectStandardOutput = true; 
        startInfo.CreateNoWindow = true; 

        using (Process process = Process.Start(startInfo))
        {
            using (StreamReader reader = process.StandardOutput)
            {
                string resultadoCPP = reader.ReadToEnd();
                txtConsola.Text += "\n" + resultadoCPP;
            }
            process.WaitForExit();
        }
    }
    catch (Exception ex)
    {
        txtConsola.Text += $"\n[Error de Comunicación]: No se pudo encontrar o ejecutar el motor C++.\nDetalle: {ex.Message}";
        txtConsola.Text += "\n\nAsegúrate de compilar el C++ y poner 'AnalizadorCPP.exe' en la misma ruta que la interfaz WPF.";
    }

    txtConsola.Text += "\n>_ ";
}

private void BtnEjecutar_Click(object sender, RoutedEventArgs e)
{
    if (!consolaExpandida) 
    {
        BtnToggleConsola_Click(null, null);
    }

    txtConsola.Text = "Corriendo programa Java...\n";
    string codigoEditor = txtCodigoEditor.Text;

    if (string.IsNullOrWhiteSpace(codigoEditor))
    {
        txtConsola.Text += "\nNo hay código para ejecutar.";
        return;
    }

    string tempFile = System.IO.Path.Combine(System.IO.Path.GetTempPath(), "temp_java_code.txt");
    System.IO.File.WriteAllText(tempFile, codigoEditor);

    try
    {
        ProcessStartInfo startInfo = new ProcessStartInfo();
        startInfo.FileName = "AnalizadorCPP.exe"; 
        
        startInfo.Arguments = $"\"{tempFile}\" --ejecutar"; 
        
        startInfo.UseShellExecute = false;
        startInfo.RedirectStandardOutput = true;
        startInfo.CreateNoWindow = true;

        using (Process process = Process.Start(startInfo))
        {
            using (System.IO.StreamReader reader = process.StandardOutput)
            {
                string resultadoEjecucion = reader.ReadToEnd();
                txtConsola.Text += "\n[Salida del Programa]:\n" + resultadoEjecucion;
            }
            process.WaitForExit();
        }
    }
    catch (Exception ex)
    {
        txtConsola.Text += $"\n[Error]: Asegúrate de que 'AnalizadorCPP.exe' esté compilado.\nDetalle: {ex.Message}";
    }

    txtConsola.Text += "\n>_ ";
}
}
}