using System;
using System.Runtime.InteropServices;
using System.Text;

namespace EscposDotNet35Sample
{
    internal static class EscposNative
    {
        // Constants
        internal const int Ok                = 0;
        internal const int CutFull           = 0;
        internal const int CodePagePc437     = 0;
        internal const int AlignLeft         = 0;
        internal const int AlignCenter       = 1;

        private const string DllName         = "escpos_native.dll";
        private const int ErrorBufferSize    = 1024;

        // Native command API
        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_create(out IntPtr command);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_destroy(IntPtr command);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_initialize(IntPtr command);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_select_code_page(IntPtr command, byte codePage);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_align(IntPtr command, byte alignment);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_text_bytes(IntPtr command, byte[] data, uint size);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_line_feed(IntPtr command);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_feed_lines(IntPtr command, byte lines);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_cut(IntPtr command, byte mode);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_data_size(IntPtr command, out uint size);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_command_copy_data(IntPtr command, byte[] buffer, uint bufferSize, out uint requiredSize);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Ansi)]
        internal static extern int escpos_command_get_last_error(IntPtr command, StringBuilder buffer, uint bufferSize, out uint requiredSize);

        // Native printer API
        [DllImport(DllName, CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Ansi)]
        internal static extern int escpos_open_spooler(string printerName, string documentName, out IntPtr printer);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_write(IntPtr printer, byte[] data, uint size);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_flush(IntPtr printer);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall)]
        internal static extern int escpos_close(IntPtr printer);

        [DllImport(DllName, CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Ansi)]
        internal static extern int escpos_get_last_error(IntPtr printer, StringBuilder buffer, uint bufferSize, out uint requiredSize);

        // Managed helpers
        internal static void CheckCommand(int result, IntPtr command)
        {
            if (result == Ok) {
                return;
            }

            throw new InvalidOperationException(GetCommandError(command, result));
        }

        internal static void CheckPrinter(int result, IntPtr printer)
        {
            if (result == Ok) {
                return;
            }

            throw new InvalidOperationException(GetPrinterError(printer, result));
        }

        internal static string GetCommandError(IntPtr command, int result)
        {
            StringBuilder buffer = new StringBuilder(ErrorBufferSize);
            uint requiredSize;

            escpos_command_get_last_error(command, buffer, (uint)buffer.Capacity, out requiredSize);

            if (buffer.Length > 0) {
                return buffer.ToString();
            }

            return "ESC/POS command failed " + result.ToString();
        }

        internal static string GetPrinterError(IntPtr printer, int result)
        {
            StringBuilder buffer = new StringBuilder(ErrorBufferSize);
            uint requiredSize;

            escpos_get_last_error(printer, buffer, (uint)buffer.Capacity, out requiredSize);

            if (buffer.Length > 0) {
                return buffer.ToString();
            }

            return "ESC/POS printer failed " + result.ToString();
        }

        internal static void WriteToSpooler(string printerName, string documentName, byte[] data)
        {
            IntPtr printer = IntPtr.Zero;
            int result     = escpos_open_spooler(printerName, documentName, out printer);

            CheckPrinter(result, printer);

            try {
                CheckPrinter(escpos_write(printer, data, (uint)data.Length), printer);
                CheckPrinter(escpos_flush(printer), printer);
            } finally {
                if (printer != IntPtr.Zero) {
                    result = escpos_close(printer);

                    if (result != Ok) {
                        throw new InvalidOperationException(GetPrinterError(IntPtr.Zero, result));
                    }
                }
            }
        }
    }

    internal sealed class EscposCommand : IDisposable
    {
        // State
        private IntPtr command;

        // Lifetime
        internal EscposCommand()
        {
            int result = EscposNative.escpos_command_create(out this.command);
            EscposNative.CheckCommand(result, this.command);
        }

        public void Dispose()
        {
            if (this.command != IntPtr.Zero) {
                EscposNative.escpos_command_destroy(this.command);
                this.command = IntPtr.Zero;
            }
        }

        // Command builders
        internal EscposCommand Initialize()
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_initialize(this.command), this.command);
            return this;
        }

        internal EscposCommand SelectCodePage(byte codePage)
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_select_code_page(this.command, codePage), this.command);
            return this;
        }

        internal EscposCommand Align(byte alignment)
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_align(this.command, alignment), this.command);
            return this;
        }

        internal EscposCommand Text(string text, Encoding encoding)
        {
            byte[] data = encoding.GetBytes(text);
            EscposNative.CheckCommand(EscposNative.escpos_command_text_bytes(this.command, data, (uint)data.Length), this.command);
            return this;
        }

        internal EscposCommand LineFeed()
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_line_feed(this.command), this.command);
            return this;
        }

        internal EscposCommand FeedLines(byte lines)
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_feed_lines(this.command, lines), this.command);
            return this;
        }

        internal EscposCommand Cut()
        {
            EscposNative.CheckCommand(EscposNative.escpos_command_cut(this.command, EscposNative.CutFull), this.command);
            return this;
        }

        internal byte[] ToArray()
        {
            uint size;
            uint requiredSize;

            EscposNative.CheckCommand(EscposNative.escpos_command_data_size(this.command, out size), this.command);

            if (size > Int32.MaxValue) {
                throw new InvalidOperationException("Command buffer is too large");
            }

            byte[] data = new byte[(int)size];
            EscposNative.CheckCommand(EscposNative.escpos_command_copy_data(this.command, data, size, out requiredSize), this.command);
            return data;
        }
    }
}
