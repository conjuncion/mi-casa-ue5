import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import preparar_version as pv  # noqa: E402
import titulo_pr as tp  # noqa: E402
import verificar_repo as vr  # noqa: E402

REGISTRO = "# Cambios\n\n## [Sin publicar]\n\n- algo nuevo\n\n## [0.1.0] - 2027-01-01\n\n- primero\n"


class Nombres(unittest.TestCase):
    def test_prefijos(self):
        self.assertIsNone(vr.error_de_nombre("Content/MiCasa/Puertas/BP_Puerta.uasset"))
        self.assertIsNone(vr.error_de_nombre("Content/MiCasa/Mapas/L_Casa.umap"))
        self.assertIsNone(vr.error_de_nombre("Content/ThirdParty/Pack/cualquiera.uasset"))
        self.assertIsNotNone(vr.error_de_nombre("Content/MiCasa/Puertas/Puerta.uasset"))
        self.assertIsNotNone(vr.error_de_nombre("Content/MiCasa/Mapas/Casa.umap"))
        self.assertIsNotNone(vr.error_de_nombre("Content/MiCasa/Baño/SM_Ducha.uasset"))


class Punteros(unittest.TestCase):
    def test_tamano(self):
        self.assertEqual(vr.tamano_puntero(vr.PUNTERO + b"oid sha256:ab\nsize 42\n"), 42)
        self.assertIsNone(vr.tamano_puntero(b"\x89PNG"))


class Versiones(unittest.TestCase):
    def test_orden(self):
        orden = ["0.1.0-alpha.2", "0.1.0-alpha.10", "0.1.0-beta.1", "0.1.0", "0.2.0", "0.10.0"]
        self.assertEqual(sorted(reversed(orden), key=pv.clave), orden)

    def test_notas_y_cierre(self):
        self.assertEqual(pv.notas(REGISTRO, "0.1.0"), "- primero")
        cerrado = pv.cerrar(REGISTRO, "0.2.0", "2027-02-01")
        self.assertEqual(pv.notas(cerrado, "0.2.0"), "- algo nuevo")
        self.assertEqual(pv.notas(cerrado, "Sin publicar"), "")
        with self.assertRaises(ValueError):
            pv.cerrar(cerrado, "0.3.0", "2027-03-01")


class Titulos(unittest.TestCase):
    def test_titulos(self):
        for bien in ("feat(puertas): abrir con llave", "fix: luz del baño", "chore: versión 0.2.0", "feat!: nuevo guardado"):
            self.assertTrue(tp.valido(bien), bien)
        for mal in ("arreglos", "feat:sin espacio", "cosa: otra", ""):
            self.assertFalse(tp.valido(mal), mal)


if __name__ == "__main__":
    unittest.main()
