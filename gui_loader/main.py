import tkinter as tk
from tkinter import ttk, filedialog, messagebox, scrolledtext
import serial
import serial.tools.list_ports
import threading
import time
import struct
import os

class DualUARTApp:
    def __init__(self, root):
        self.root = root
        self.root.title("STM32 UART Tool - Programmer & Terminal")
        self.root.geometry("800x600")

        self.serial_port = None
        self.is_connected = False
        self.upload_thread = None

        self.notebook = ttk.Notebook(root)
        self.notebook.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        self.upload_frame = ttk.Frame(self.notebook)
        self.notebook.add(self.upload_frame, text="Firmware Upload")
        self.setup_upload_tab()


        self.terminal_frame = ttk.Frame(self.notebook)
        self.notebook.add(self.terminal_frame, text="Serial Terminal")
        self.setup_terminal_tab()


        self.setup_common_controls()

        self.refresh_ports()

    def setup_common_controls(self):

        top_frame = ttk.LabelFrame(self.root, text="Connection Settings", padding=5)
        top_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Label(top_frame, text="Port:").grid(row=0, column=0, padx=5, pady=2, sticky=tk.W)
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(top_frame, textvariable=self.port_var, width=15)
        self.port_combo.grid(row=0, column=1, padx=5, pady=2)

        ttk.Button(top_frame, text="Refresh", command=self.refresh_ports).grid(row=0, column=2, padx=5)

        ttk.Label(top_frame, text="Baudrate:").grid(row=0, column=3, padx=5, pady=2, sticky=tk.W)
        self.baud_var = tk.IntVar(value=9600)
        baud_combo = ttk.Combobox(top_frame, textvariable=self.baud_var,
                                  values=[9600, 19200, 38400, 57600, 115200], width=10)
        baud_combo.grid(row=0, column=4, padx=5, pady=2)


        self.connect_btn = ttk.Button(top_frame, text="Open Port", command=self.toggle_port)
        self.connect_btn.grid(row=0, column=5, padx=10)


        self.status_label = ttk.Label(top_frame, text="Not connected", foreground="red")
        self.status_label.grid(row=0, column=6, padx=10)

    def setup_upload_tab(self):

        file_frame = ttk.LabelFrame(self.upload_frame, text="Firmware File", padding=5)
        file_frame.pack(fill=tk.X, padx=10, pady=5)

        self.file_path = tk.StringVar()
        ttk.Entry(file_frame, textvariable=self.file_path, width=60).grid(row=0, column=0, padx=5, pady=2)
        ttk.Button(file_frame, text="Browse...", command=self.browse_file).grid(row=0, column=1, padx=5)


        progress_frame = ttk.LabelFrame(self.upload_frame, text="Upload Progress", padding=5)
        progress_frame.pack(fill=tk.X, padx=10, pady=5)

        self.progress = ttk.Progressbar(progress_frame, orient=tk.HORIZONTAL, length=400, mode='determinate')
        self.progress.pack(fill=tk.X, padx=5, pady=5)
        self.status_var = tk.StringVar(value="Ready")
        ttk.Label(progress_frame, textvariable=self.status_var).pack(anchor=tk.W, padx=5)


        self.upload_btn = ttk.Button(self.upload_frame, text="Upload Firmware", command=self.start_upload, width=20)
        self.upload_btn.pack(pady=10)


        log_frame = ttk.LabelFrame(self.upload_frame, text="Log", padding=5)
        log_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        self.log_text = scrolledtext.ScrolledText(log_frame, height=10, wrap=tk.WORD, state=tk.DISABLED)
        self.log_text.pack(fill=tk.BOTH, expand=True)

    def setup_terminal_tab(self):

        send_frame = ttk.Frame(self.terminal_frame)
        send_frame.pack(fill=tk.X, padx=10, pady=5)

        self.cmd_entry = ttk.Entry(send_frame, width=60)
        self.cmd_entry.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(0,5))
        self.cmd_entry.bind("<Return>", lambda e: self.send_command())

        self.send_btn = ttk.Button(send_frame, text="Send Command", command=self.send_command)
        self.send_btn.pack(side=tk.RIGHT)

  
        term_frame = ttk.LabelFrame(self.terminal_frame, text="Terminal Output", padding=5)
        term_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        self.term_text = scrolledtext.ScrolledText(term_frame, height=15, wrap=tk.WORD, state=tk.DISABLED,
                                                   bg="black", fg="white")
        self.term_text.pack(fill=tk.BOTH, expand=True)

        clear_btn = ttk.Button(self.terminal_frame, text="Clear Terminal", command=self.clear_terminal)
        clear_btn.pack(pady=5)

    def refresh_ports(self):
        ports = [port.device for port in serial.tools.list_ports.comports()]
        self.port_combo['values'] = ports
        if ports:
            self.port_var.set(ports[0])

    def toggle_port(self):
        if self.is_connected and self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
            self.is_connected = False
            self.connect_btn.config(text="Open Port")
            self.status_label.config(text="Not connected", foreground="red")
            self.log_message("Port closed", "INFO")
        else:
            try:
                self.serial_port = serial.Serial(
                    port=self.port_var.get(),
                    baudrate=self.baud_var.get(),
                    timeout=1,
                    write_timeout=100
                )
                self.is_connected = True
                self.connect_btn.config(text="Close Port")
                self.status_label.config(text=f"Connected to {self.port_var.get()} @ {self.baud_var.get()} baud",
                                         foreground="green")
                self.log_message(f"Port {self.port_var.get()} opened at {self.baud_var.get()} baud", "INFO")

                self.start_reader()
            except Exception as e:
                messagebox.showerror("Port Error", f"Cannot open port: {e}")

    def start_reader(self):

        def reader():
            while self.is_connected and self.serial_port and self.serial_port.is_open:
                try:
                    if self.serial_port.in_waiting:
                        data = self.serial_port.read(self.serial_port.in_waiting)
                        self.root.after(0, lambda d=data: self.display_terminal_data(d))
                    time.sleep(0.05)
                except:
                    break
        if self.is_connected:
            threading.Thread(target=reader, daemon=True).start()

    def display_terminal_data(self, data):

        try:
            text = data.decode('utf-8', errors='replace')
        except:
            text = str(data)
        self.term_text.config(state=tk.NORMAL)
        self.term_text.insert(tk.END, text)
        self.term_text.see(tk.END)
        self.term_text.config(state=tk.DISABLED)

    def send_command(self):

        if not self.is_connected:
            messagebox.showerror("Not connected", "Open COM port first")
            return
        cmd = self.cmd_entry.get()
        if not cmd:
            return
        try:
            self.serial_port.write((cmd + "\r\n").encode())
            self.cmd_entry.delete(0, tk.END)

            self.term_text.config(state=tk.NORMAL)
            self.term_text.insert(tk.END, f"\n[TX] {cmd}\n")
            self.term_text.see(tk.END)
            self.term_text.config(state=tk.DISABLED)
        except Exception as e:
            messagebox.showerror("Send Error", str(e))

    def clear_terminal(self):
        self.term_text.config(state=tk.NORMAL)
        self.term_text.delete(1.0, tk.END)
        self.term_text.config(state=tk.DISABLED)

    def browse_file(self):
        filename = filedialog.askopenfilename(filetypes=[("Binary files", "*.bin"), ("All files", "*.*")])
        if filename:
            self.file_path.set(filename)

    def log_message(self, message, level="INFO"):
        timestamp = time.strftime("%H:%M:%S")
        self.log_text.config(state=tk.NORMAL)
        self.log_text.insert(tk.END, f"[{timestamp}] [{level}] {message}\n")
        self.log_text.see(tk.END)
        self.log_text.config(state=tk.DISABLED)
        self.root.update_idletasks()

    def start_upload(self):
        if not self.is_connected:
            messagebox.showerror("Error", "COM port not opened. Click 'Open Port' first.")
            return
        if not self.file_path.get():
            messagebox.showerror("Error", "No firmware file selected")
            return
        if not os.path.exists(self.file_path.get()):
            messagebox.showerror("Error", "File does not exist")
            return

        self.upload_btn.config(state=tk.DISABLED)
        self.progress['value'] = 0
        self.status_var.set("Uploading...")
        threading.Thread(target=self.upload_firmware, daemon=True).start()

    def upload_firmware(self):

        try:
            with open(self.file_path.get(), 'rb') as f:
                data = f.read()
            size = len(data)
            self.log_message(f"Firmware size: {size} bytes")


            self.serial_port.write(struct.pack('<I', size))

            self.serial_port.write(data)

            time.sleep(0.2)
            response = b''
            start = time.time()
            while time.time() - start < 2:
                if self.serial_port.in_waiting:
                    response += self.serial_port.read(self.serial_port.in_waiting)
                else:
                    time.sleep(0.05)

            try:
                resp_str = response.decode('ascii')
            except:
                resp_str = str(response)
            self.log_message(f"Response: {resp_str}", "INFO")
            self.progress['value'] = 100
            self.status_var.set("Upload ready")
            self.log_message("Upload finished", "SUCCESS")
        except Exception as e:
            self.log_message(f"Upload error: {str(e)}", "ERROR")
        finally:
            self.upload_btn.config(state=tk.NORMAL)

if __name__ == "__main__":
    root = tk.Tk()
    app = DualUARTApp(root)
    root.mainloop()