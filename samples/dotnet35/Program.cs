using System;
using System.Text;

namespace EscposDotNet35Sample
{
    internal static class Program
    {
        // Entry point
        private static int Main(string[] args)
        {
            try {
                byte[] data = BuildSampleReceipt();

                Console.WriteLine("Command bytes");
                Console.WriteLine(ToHex(data));

                if (args.Length >= 2 && String.Equals(args[0], "spooler", StringComparison.OrdinalIgnoreCase)) {
                    EscposNative.WriteToSpooler(args[1], "ESC/POS native sample", data);
                    Console.WriteLine("Sent to spooler");
                    return 0;
                }

                Console.WriteLine("Run with spooler \"Printer Name\" to print through Windows spooler");
                return 0;
            } catch (Exception error) {
                Console.Error.WriteLine(error.Message);
                return 1;
            }
        }

        // Receipt sample
        private static byte[] BuildSampleReceipt()
        {
            using (EscposCommand command = new EscposCommand()) {
                command
                    .Initialize()
                    .SelectCodePage(EscposNative.CodePagePc437)
                    .Align(EscposNative.AlignCenter)
                    .Text("ESC/POS native sample", Encoding.ASCII)
                    .LineFeed()
                    .Align(EscposNative.AlignLeft)
                    .Text("Built from .NET 3.5 P/Invoke", Encoding.ASCII)
                    .LineFeed()
                    .Text("Command buffer copied from native DLL", Encoding.ASCII)
                    .FeedLines(3)
                    .Cut();

                return command.ToArray();
            }
        }

        // Hex output
        private static string ToHex(byte[] data)
        {
            StringBuilder builder = new StringBuilder(data.Length * 3);

            for (int index = 0; index < data.Length; index++) {
                if (index > 0) {
                    builder.Append(' ');
                }

                builder.Append(data[index].ToString("X2"));
            }

            return builder.ToString();
        }
    }
}
