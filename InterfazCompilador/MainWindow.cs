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

            txtConsola.Text = "Iniciando compilación...\n";
            txtConsola.Text += $"Analizando sintaxis...\n";
            txtConsola.Text += "Generando código de 3 direcciones...\n";
            txtConsola.Text += "\n¡ÉXITO! Código compilado correctamente (0 errores).";
        }

        private void BtnEjecutar_Click(object sender, RoutedEventArgs e)
        {
            if (!consolaExpandida) 
            {
                BtnToggleConsola_Click(null, null);
            }

            txtConsola.Text += "\n\nEjecutando programa...\n";
            txtConsola.Text += "El resultado es: (simulación)\n>_ ";
        }
    }
}