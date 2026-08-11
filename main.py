import os
import ctypes
from array import array
from PIL import Image, ImageDraw

from kivy.clock import Clock
from kivy.graphics import Color, Line, Rectangle, InstructionGroup
from kivy.uix.widget import Widget
from kivy.metrics import dp
from kivy.core.window import Window

from kivymd.app import MDApp
from kivymd.uix.screen import MDScreen
from kivymd.uix.boxlayout import MDBoxLayout
from kivymd.uix.button import MDButton, MDButtonText
from kivymd.uix.label import MDLabel
from kivymd.uix.card import MDCard


# ---------------------------------------------------------
# Load native ANN library
# ---------------------------------------------------------

def load_native_library():
    from kivy.utils import platform

    if platform == "android":
        try:
            ctypes.CDLL("libm.so", mode=ctypes.RTLD_GLOBAL)
        except Exception as e:
            print(f"[WARN] Failed to preload libm.so: {e}")

    possible_names = ["libmnist_test.so", "libmnist.so"]
    search_paths = []

    if platform == "android":
        try:
            from jnius import autoclass
            PythonActivity = autoclass("org.kivy.android.PythonActivity")
            activity = PythonActivity.mActivity
            app_info = activity.getApplicationInfo()
            native_dir = app_info.nativeLibraryDir
            
            for name in possible_names:
                search_paths.append(os.path.join(native_dir, name))
        except Exception as e:
            print(f"[WARN] Pyjnius error: {e}")

        app_dir = os.environ.get("ANDROID_PRIVATE", "")
        if app_dir:
            for name in possible_names:
                search_paths.append(os.path.join(app_dir, name))
                search_paths.append(os.path.join(os.path.dirname(app_dir), name))
                search_paths.append(os.path.join(os.path.dirname(app_dir), "lib", name))
    else:
        app_dir = os.path.dirname(os.path.abspath(__file__))
        for name in possible_names:
            search_paths.append(os.path.join(app_dir, name))

    for path in search_paths:
        if os.path.exists(path):
            try:
                lib = ctypes.CDLL(path, mode=ctypes.RTLD_GLOBAL)
                print(f"[INFO] Successfully loaded native library from: {path}")
                return lib
            except OSError as err:
                print(f"[WARN] Failed loading library at {path}: {err}")
                continue

    raise FileNotFoundError(
        f"ANN library not found. Checked paths:\n" + "\n".join(search_paths)
    )


c_model = load_native_library()

c_model.predict_digit.argtypes = [
    ctypes.POINTER(ctypes.c_double)
]
c_model.predict_digit.restype = ctypes.c_int


# ---------------------------------------------------------
# Drawing Canvas Widget
# ---------------------------------------------------------

class DrawingCanvas(Widget):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        self.line_width = dp(12)
        self.has_drawing = False

        # Dedicated instruction group for drawing strokes
        self.drawing_instructions = InstructionGroup()

        # In-memory PIL Image buffer (White digit on Black background)
        self.pil_image = None
        self.pil_draw = None

        # Set up background graphics context safely
        with self.canvas.before:
            Color(1, 1, 1, 1)  # White UI background
            self.bg_rect = Rectangle(pos=self.pos, size=self.size)

        # Set up default drawing stroke color ONCE inside the group
        self.drawing_instructions.add(Color(0, 0, 0, 1))
        self.canvas.add(self.drawing_instructions)

        self.bind(pos=self._update_bg, size=self._update_bg)

    def _update_bg(self, *args):
        self.bg_rect.pos = self.pos
        self.bg_rect.size = self.size
        
        # Initialize or resize in-memory image buffer
        w, h = max(1, int(self.width)), max(1, int(self.height))
        if not self.pil_image or self.pil_image.size != (w, h):
            self.pil_image = Image.new("L", (w, h), 0)
            self.pil_draw = ImageDraw.Draw(self.pil_image)

    def on_touch_down(self, touch):
        if self.collide_point(*touch.pos):
            self.has_drawing = True
            
            # 1. Screen Rendering: Create ONLY the Line object
            line = Line(points=(touch.x, touch.y), width=self.line_width)
            self.drawing_instructions.add(line)
            touch.ud["line"] = line

            # 2. In-Memory PIL Drawing
            px = touch.x - self.x
            py = self.height - (touch.y - self.y)
            touch.ud["last_pil_pos"] = (px, py)

            if self.pil_draw:
                r = self.line_width / 2.0
                self.pil_draw.ellipse([px - r, py - r, px + r, py + r], fill=255)

            return True
        return super().on_touch_down(touch)

    def on_touch_move(self, touch):
        if "line" in touch.ud and self.collide_point(*touch.pos):
            # 1. Screen Line Update
            touch.ud["line"].points += [touch.x, touch.y]

            # 2. In-Memory PIL Line Update
            px = touch.x - self.x
            py = self.height - (touch.y - self.y)

            if "last_pil_pos" in touch.ud and self.pil_draw:
                last_px, last_py = touch.ud["last_pil_pos"]
                r = self.line_width / 2.0
                self.pil_draw.line([last_px, last_py, px, py], fill=255, width=int(self.line_width))
                self.pil_draw.ellipse([px - r, py - r, px + r, py + r], fill=255)

            touch.ud["last_pil_pos"] = (px, py)
            return True
        return super().on_touch_move(touch)

    def clear_canvas(self):
        self.has_drawing = False
        
        # Safely clear line instructions without removing the root Color instruction
        self.drawing_instructions.clear()
        self.drawing_instructions.add(Color(0, 0, 0, 1))
        
        # Reset in-memory drawing buffer
        w, h = max(1, int(self.width)), max(1, int(self.height))
        self.pil_image = Image.new("L", (w, h), 0)
        self.pil_draw = ImageDraw.Draw(self.pil_image)

    def get_image_array(self):
        if not self.pil_image or not self.has_drawing:
            return [0.0] * 784

        img = self.pil_image.copy()
        bbox = img.getbbox()

        if bbox:
            digit = img.crop(bbox)
            w, h = digit.size
            scale = min(20.0 / w, 20.0 / h)

            new_w = max(1, round(w * scale))
            new_h = max(1, round(h * scale))

            digit = digit.resize(
                (new_w, new_h),
                Image.Resampling.BILINEAR
            )

            final_img = Image.new("L", (28, 28), 0)
            x = (28 - new_w) // 2
            y = (28 - new_h) // 2
            final_img.paste(digit, (x, y))
            img = final_img
        else:
            return [0.0] * 784

        pixels = img.getdata()
        return [pixel / 255.0 for pixel in pixels]


# ---------------------------------------------------------
# UI Layout Components
# ---------------------------------------------------------

class ResultPanel(MDBoxLayout):
    def __init__(self, **kwargs):
        super().__init__(orientation="vertical", spacing=dp(12), padding=dp(16), **kwargs)
        self.size_hint_x = 0.35

        title_label = MDLabel(
            text="Result",
            halign="center",
            font_style="Title",
            size_hint_y=None,
            height=dp(40),
        )

        self.result_card = MDCard(
            orientation="vertical",
            padding=dp(12),
            size_hint_y=None,
            height=dp(140),
            radius=[16, 16, 16, 16],
        )
        self.digit_label = MDLabel(
            text="?",
            halign="center",
            font_style="Display",
            role="large",
        )
        self.status_label = MDLabel(
            text="Draw a digit and press Predict",
            halign="center",
            theme_text_color="Secondary",
        )
        self.result_card.add_widget(self.digit_label)
        self.result_card.add_widget(self.status_label)

        self.add_widget(title_label)
        self.add_widget(self.result_card)

    def show_prediction(self, digit):
        self.digit_label.text = str(digit)
        self.status_label.text = "Prediction successful!"

    def show_empty_warning(self):
        self.digit_label.text = "?"
        self.status_label.text = "Canvas is empty. Draw a digit first."

    def reset(self):
        self.digit_label.text = "?"
        self.status_label.text = "Draw a digit and press Predict"


# ---------------------------------------------------------
# Main Application
# ---------------------------------------------------------

class DigitRecognizerApp(MDApp):
    def build(self):
        self.theme_cls.theme_style = "Light"
        self.theme_cls.primary_palette = "Blue"
        Window.size = (900, 600)

        screen = MDScreen()
        root = MDBoxLayout(orientation="horizontal", padding=dp(16), spacing=dp(16))

        left_box = MDBoxLayout(orientation="vertical", spacing=dp(12))

        canvas_card = MDCard(radius=[16, 16, 16, 16], padding=dp(4))
        self.drawing_canvas = DrawingCanvas()
        canvas_card.add_widget(self.drawing_canvas)

        button_row = MDBoxLayout(orientation="horizontal", spacing=dp(12), size_hint_y=None, height=dp(56))

        clear_btn = MDButton(style="tonal", on_release=self.on_clear)
        clear_btn.add_widget(MDButtonText(text="Clear"))

        predict_btn = MDButton(style="filled", on_release=self.on_predict)
        predict_btn.add_widget(MDButtonText(text="Predict"))

        button_row.add_widget(clear_btn)
        button_row.add_widget(predict_btn)

        left_box.add_widget(canvas_card)
        left_box.add_widget(button_row)

        self.result_panel = ResultPanel()

        root.add_widget(left_box)
        root.add_widget(self.result_panel)
        screen.add_widget(root)

        return screen

    def on_clear(self, *args):
        self.drawing_canvas.clear_canvas()
        self.result_panel.reset()

    def on_predict(self, *args):
        if not self.drawing_canvas.has_drawing:
            self.result_panel.show_empty_warning()
            return

        def _do_predict(dt):
            try:
                pixels = self.drawing_canvas.get_image_array()
                flat_arr = array("d", pixels)
                data_ptr = (ctypes.c_double * len(flat_arr)).from_buffer(flat_arr)

                prediction = c_model.predict_digit(data_ptr)
                self.result_panel.show_prediction(prediction)
            except Exception as e:
                print(f"[ERROR] Prediction failed: {e}")

        Clock.schedule_once(_do_predict, 0.01)


if __name__ == "__main__":
    DigitRecognizerApp().run()