#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <clocale>
#include <windows.h>
 
using namespace std;
 
 
// --- ESTRUCTURAS SEG�N EL PARCIAL ---
struct Usuario {
    int idUsuario;
    string nombre;
    string correoElectronico;
    string contrasena;
    string direccion;
    string metodoDePago;
};
 
struct Producto {
    int idProducto;
    string nombre;
    string descripcion;
    double precio;
    int stock;
};
 
struct Comentario {
    int idComentario;
    Producto producto;
    Usuario usuario;
    string texto;
    string fecha;
};
 
struct CarritoDeCompras {
    int idCarrito;
    Usuario usuario;
    vector<Producto> productos;
    double subtotal = 0;
};
 
struct OrdenDeCompra {
    int idOrden;
    Usuario usuario;
    vector<Producto> productos;
    double subtotal;
    double descuento = 0;   // Monto descontado por bono (0 si no hay)
    double impuestos;
    double envio;
    double total;
};
 
struct EstadisticaProducto {
    int idProducto;
    string nombre;
    int cantidadVendida;
    vector<int> ordenes;
};

// --- BONO DE DESCUENTO ---
const double UMBRAL_BONO = 500.0;   // Si el total de la orden supera este valor, se regala bono
const double PORCENTAJE_BONO = 0.50; // 50% de descuento

struct Bono {
    int idBono;
    int idUsuario;
    double porcentaje;   // 0.50 = 50%
    bool usado;
    int idOrdenOrigen;   // Orden que generó el bono
};

// --- FUNCIONES DE BONO ---

void guardarBono(const Bono& b) {
    ofstream f("Bonos.txt", ios::app);
    if (f.is_open()) {
        f << b.idBono << ";"
          << b.idUsuario << ";"
          << b.porcentaje << ";"
          << (b.usado ? 1 : 0) << ";"
          << b.idOrdenOrigen << "\n";
        f.close();
    }
}

// Reescribe todos los bonos (para marcar uno como usado)
void reescribirBonos(const vector<Bono>& bonos) {
    ofstream f("Bonos.txt", ios::trunc);
    if (f.is_open()) {
        for (const auto& b : bonos)
            f << b.idBono << ";"
              << b.idUsuario << ";"
              << b.porcentaje << ";"
              << (b.usado ? 1 : 0) << ";"
              << b.idOrdenOrigen << "\n";
        f.close();
    }
}

void cargarBonos(vector<Bono>& bonos) {
    bonos.clear();
    ifstream f("Bonos.txt");
    if (!f.is_open()) return;
    string linea;
    while (getline(f, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        Bono b;
        string temp;
        try {
            getline(ss, temp, ';'); b.idBono         = stoi(temp);
            getline(ss, temp, ';'); b.idUsuario       = stoi(temp);
            getline(ss, temp, ';'); b.porcentaje      = stod(temp);
            getline(ss, temp, ';'); b.usado           = (stoi(temp) == 1);
            getline(ss, temp);     b.idOrdenOrigen    = stoi(temp);
            bonos.push_back(b);
        } catch (...) {}
    }
    f.close();
}

// Devuelve puntero al primer bono disponible del usuario, o nullptr si no tiene
Bono* buscarBonoDisponible(vector<Bono>& bonos, int idUsuario) {
    for (auto& b : bonos)
        if (b.idUsuario == idUsuario && !b.usado)
            return &b;
    return nullptr;
}
 
// --- FUNCIONES DE UTILIDAD ---
string aMayusculas(string s) {
    transform(s.begin(), s.end(), s.begin(), ::toupper);
    return s;
}
 
void limpiarSalto(string &s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
}
 
// --- CARGA DE ARCHIVOS ---
 
void cargarUsuarios(vector<Usuario>& v) {
    ifstream archivo("Usuarios.txt");
    if (!archivo.is_open()) {
        cout << "ERROR: No se pudo abrir Usuarios.txt" << endl;
        return;
    }
    string linea;
    getline(archivo, linea); // encabezado
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        Usuario u;
        string temp;
        try {
            getline(ss, temp, ',');
            if (temp.empty()) continue;
            u.idUsuario = stoi(temp);
            getline(ss, u.nombre, ',');
            getline(ss, u.correoElectronico, ',');
            getline(ss, u.contrasena, ',');
            getline(ss, u.direccion, ',');
            getline(ss, u.metodoDePago);
            limpiarSalto(u.metodoDePago);
            v.push_back(u);
        } catch (...) {
            cout << "Error leyendo usuario: " << linea << endl;
        }
    }
}
 
void cargarProductos(vector<Producto>& v) {
    ifstream archivo("Productos.txt");
    if (!archivo.is_open()) {
        cout << "ERROR: No se pudo abrir Productos.txt" << endl;
        return;
    }
    string linea;
    getline(archivo, linea);
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        Producto p;
        string temp;
        try {
            getline(ss, temp, ',');
            if (temp.empty()) continue;
            p.idProducto = stoi(temp);
            getline(ss, p.nombre, ',');
            getline(ss, p.descripcion, ',');
            getline(ss, temp, ',');
            p.precio = stod(temp);
            getline(ss, temp);
            limpiarSalto(temp);
            p.stock = stoi(temp);
            v.push_back(p);
        } catch (...) {
            cout << "Error leyendo producto: " << linea << endl;
        }
    }
}
 
void cargarComentarios(
    vector<Comentario>& v,
    const vector<Producto>& prods,
    const vector<Usuario>& usrs
) {
    ifstream archivo("Comentarios.txt");
    if (!archivo.is_open()) {
        cout << "ERROR: No se pudo abrir Comentarios.txt" << endl;
        return;
    }
    string linea;
    getline(archivo, linea);
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        Comentario c;
        string temp, nombreProd, nombreUsr;
        try {
            getline(ss, temp, ',');
            if (temp.empty()) continue;
            c.idComentario = stoi(temp);
            getline(ss, nombreProd, ',');
            getline(ss, nombreUsr, ',');
            getline(ss, c.texto, ',');
            getline(ss, c.fecha);
            limpiarSalto(c.fecha);
            for (const auto& p : prods)
                if (p.nombre == nombreProd) { c.producto = p; break; }
            for (const auto& u : usrs)
                if (u.nombre == nombreUsr) { c.usuario = u; break; }
            v.push_back(c);
        } catch (...) {
            cout << "Error leyendo comentario: " << linea << endl;
        }
    }
}
 
void cargarOrdenes(
    vector<OrdenDeCompra>& ordenes,
    const vector<Usuario>& usuarios,
    const vector<Producto>& productos)
{
    ifstream archivo("Ordenes.txt");
    if (!archivo.is_open()) return;
    string linea;
    while (getline(archivo, linea)) {
        stringstream ss(linea);
        OrdenDeCompra orden;
        string temp, listaProductos;
        getline(ss, temp, ';'); orden.idOrden = stoi(temp);
        int idUsuario;
        getline(ss, temp, ';'); idUsuario = stoi(temp);
        getline(ss, temp, ';'); orden.subtotal = stod(temp);
        getline(ss, temp, ';'); orden.impuestos = stod(temp);
        getline(ss, temp, ';'); orden.envio = stod(temp);
        getline(ss, temp, ';'); orden.total = stod(temp);
        getline(ss, listaProductos);
        for (const auto& u : usuarios)
            if (u.idUsuario == idUsuario) { orden.usuario = u; break; }
        stringstream ssProd(listaProductos);
        while (getline(ssProd, temp, ',')) {
            int idProd = stoi(temp);
            for (const auto& p : productos)
                if (p.idProducto == idProd) { orden.productos.push_back(p); break; }
        }
        ordenes.push_back(orden);
    }
    archivo.close();
}
 
// --- FUNCIONES ADMINISTRATIVAS ---
 
void listarProductosMasVendidos(const vector<OrdenDeCompra>& ordenes) {
    vector<EstadisticaProducto> estadisticas;
    for (const auto& orden : ordenes) {
        for (const auto& producto : orden.productos) {
            bool encontrado = false;
            for (auto& est : estadisticas) {
                if (est.idProducto == producto.idProducto) {
                    est.cantidadVendida++;
                    if (find(est.ordenes.begin(), est.ordenes.end(), orden.idOrden) == est.ordenes.end())
                        est.ordenes.push_back(orden.idOrden);
                    encontrado = true;
                    break;
                }
            }
            if (!encontrado) {
                EstadisticaProducto nuevo;
                nuevo.idProducto = producto.idProducto;
                nuevo.nombre = producto.nombre;
                nuevo.cantidadVendida = 1;
                nuevo.ordenes.push_back(orden.idOrden);
                estadisticas.push_back(nuevo);
            }
        }
    }
    sort(estadisticas.begin(), estadisticas.end(),
        [](const EstadisticaProducto& a, const EstadisticaProducto& b) {
            return a.cantidadVendida > b.cantidadVendida;
        });
    cout << "\n=========== REPORTE GENERAL DE VENTAS ===========\n";
    for (const auto& est : estadisticas) {
        cout << "\nID Producto: " << est.idProducto;
        cout << "\nNombre: " << est.nombre;
        cout << "\nCantidad Vendida Total: " << est.cantidadVendida;
        cout << "\nOrdenes: ";
        for (int id : est.ordenes) cout << id << " ";
        cout << "\n------------------------------------\n";
    }
}
 
void mostrarGanancias(const vector<OrdenDeCompra>& ordenes) {
    double subtotal = 0, impuestos = 0, total = 0;
    for (const auto& orden : ordenes) {
        subtotal += orden.subtotal;
        impuestos += orden.impuestos;
        total += orden.total;
    }
    cout << "\n===== GANANCIAS DE LA PLATAFORMA =====\n";
    cout << "Subtotal General: $" << subtotal << endl;
    cout << "Impuestos Generales: $" << impuestos << endl;
    cout << "Total General: $" << total << endl;
}
 
void menuAdministrativo(const vector<OrdenDeCompra>& ordenes) {
    int opAdmin;
    do {
        cout << "\n===== MENU ADMINISTRATIVO =====\n";
        cout << "1. Productos mas vendidos\n";
        cout << "2. Ganancias de la plataforma\n";
        cout << "0. Volver\n";
        cout << "Opcion: ";
        cin >> opAdmin;
        if (opAdmin == 1) listarProductosMasVendidos(ordenes);
        else if (opAdmin == 2) mostrarGanancias(ordenes);
    } while (opAdmin != 0);
}
 
// ============================================================
// PUNTO 1 - FUNCIONES DE CARRITO
// ============================================================
 
// Retorna cu�ntos carritos tiene un usuario
int contarCarritosDeUsuario(const vector<CarritoDeCompras>& carritos, int idUsuario) {
    int contador = 0;
    for (const auto& c : carritos)
        if (c.usuario.idUsuario == idUsuario) contador++;
    return contador;
}
 
// Muestra todos los carritos del usuario logueado con sus productos y subtotal
void listarCarritosDeUsuario(const vector<CarritoDeCompras>& carritos, int idUsuario) {
    cout << "\n========== MIS CARRITOS ==========\n";
    bool tieneCarrito = false;
    for (const auto& c : carritos) {
        if (c.usuario.idUsuario == idUsuario) {
            tieneCarrito = true;
            cout << "\nCarrito #" << c.idCarrito;
            cout << "\n---------------------------------\n";
            if (c.productos.empty()) {
                cout << "  (Sin productos aun)\n";
            } else {
                for (const auto& p : c.productos)
                    cout << "  - [ID:" << p.idProducto << "] " << p.nombre
                         << "  ->  $" << p.precio << "\n";
            }
            cout << "  Subtotal: $" << c.subtotal << "\n";
        }
    }
    if (!tieneCarrito)
        cout << "No tienes carritos creados aun.\n";
    cout << "==================================\n";
}
 
// Crea un nuevo carrito vac�o para el usuario (respetando l�mite de 2)
// Devuelve el �ndice del carrito creado en el vector, o -1 si no se pudo crear
int crearCarrito(vector<CarritoDeCompras>& carritos, const Usuario& usuario) {
    if (contarCarritosDeUsuario(carritos, usuario.idUsuario) >= 2) {
        cout << ">> No puedes tener mas de 2 carritos activos.\n";
        return -1;
    }
    int nuevoId = carritos.empty() ? 1 : carritos.back().idCarrito + 1;
    CarritoDeCompras nuevo;
    nuevo.idCarrito = nuevoId;
    nuevo.usuario = usuario;
    carritos.push_back(nuevo);
    cout << ">> Carrito #" << nuevoId << " creado exitosamente.\n";
    return (int)carritos.size() - 1;
}
 
// Agrega un producto a un carrito espec�fico del usuario
// Muestra los carritos del usuario para que elija a cu�l agregar
void agregarProductoAlCarrito(
    vector<CarritoDeCompras>& carritos,
    vector<Producto>& productos,
    const Usuario& usuario)
{
    // --- Verificar que el usuario tenga al menos un carrito ---
    if (contarCarritosDeUsuario(carritos, usuario.idUsuario) == 0) {
        cout << ">> No tienes carritos. Primero crea uno desde el menu.\n";
        return;
    }
 
    // --- Mostrar productos disponibles ---
    cout << "\n[ CATALOGO DE PRODUCTOS DISPONIBLES ]\n";
    cout << "--------------------------------------\n";
    bool hayStock = false;
    for (const auto& p : productos) {
        if (p.stock > 0) {
            cout << "  ID: " << p.idProducto
                 << " | " << p.nombre
                 << " | $" << p.precio
                 << " | Stock: " << p.stock << "\n";
            hayStock = true;
        }
    }
    if (!hayStock) {
        cout << ">> No hay productos con stock disponible.\n";
        return;
    }
 
    // --- Elegir producto ---
    int idProducto;
    cout << "\nIngresa el ID del producto a agregar (0 para cancelar): ";
    cin >> idProducto;
    if (idProducto == 0) return;
 
    Producto* prodSeleccionado = nullptr;
    for (auto& p : productos) {
        if (p.idProducto == idProducto && p.stock > 0) {
            prodSeleccionado = &p;
            break;
        }
    }
    if (prodSeleccionado == nullptr) {
        cout << ">> Producto no encontrado o sin stock.\n";
        return;
    }
 
    // --- Elegir a qu� carrito agregar ---
    cout << "\n[ SELECCIONA EL CARRITO DESTINO ]\n";
    cout << "-----------------------------------\n";
    vector<int> indicesCarritos; // �ndices en el vector principal
    int opcion = 1;
    for (int i = 0; i < (int)carritos.size(); i++) {
        if (carritos[i].usuario.idUsuario == usuario.idUsuario) {
            cout << "  " << opcion << ". Carrito #" << carritos[i].idCarrito
                 << " (" << carritos[i].productos.size() << " producto(s)"
                 << " | Subtotal: $" << carritos[i].subtotal << ")\n";
            indicesCarritos.push_back(i);
            opcion++;
        }
    }
    cout << "\nSelecciona carrito (0 para cancelar): ";
    int selCarrito;
    cin >> selCarrito;
 
    if (selCarrito == 0) return;
    if (selCarrito < 1 || selCarrito > (int)indicesCarritos.size()) {
        cout << ">> Opcion invalida.\n";
        return;
    }
 
    // --- Agregar producto al carrito seleccionado ---
    int idx = indicesCarritos[selCarrito - 1];
    carritos[idx].productos.push_back(*prodSeleccionado);
    carritos[idx].subtotal += prodSeleccionado->precio;
    prodSeleccionado->stock--;
 
    cout << ">> '" << prodSeleccionado->nombre
         << "' agregado al Carrito #" << carritos[idx].idCarrito
         << ". Stock restante: " << prodSeleccionado->stock << "\n";
}
 
// ============================================================
// PAGAR CARRITO (Punto 2 + Req. 4b/4c: bonos y descuentos)
// ============================================================
void pagarCarrito(
    vector<CarritoDeCompras>& carritos,
    vector<OrdenDeCompra>& ordenes,
    vector<Bono>& bonos,
    const Usuario& usuarioLogueado)
{
    vector<int> indicesCarritosUsuario;
    for (int j = 0; j < (int)carritos.size(); j++)
        if (carritos[j].usuario.idUsuario == usuarioLogueado.idUsuario)
            indicesCarritosUsuario.push_back(j);

    if (indicesCarritosUsuario.empty()) {
        cout << ">> No tienes carritos activos para pagar.\n";
        return;
    }

    // --- Verificar si el usuario tiene un bono disponible ---
    Bono* bonoActivo = buscarBonoDisponible(bonos, usuarioLogueado.idUsuario);

    cout << "\n--- PAGAR CARRITO ---\n";
    if (bonoActivo) {
        cout << ">> *** TIENES UN BONO ACTIVO: "
             << (int)(bonoActivo->porcentaje * 100)
             << "% de descuento sobre el subtotal! ***\n";
    }

    for (int i = 0; i < (int)indicesCarritosUsuario.size(); i++) {
        const auto& c = carritos[indicesCarritosUsuario[i]];
        cout << i + 1 << ". Carrito #" << c.idCarrito
             << " (" << c.productos.size() << " producto(s)"
             << " | Subtotal: $" << c.subtotal << ")\n";
    }

    int opcPago;
    cout << "Elige un carrito para pagar (0 para cancelar): ";
    cin >> opcPago;

    if (opcPago == 0) return;
    if (opcPago < 1 || opcPago > (int)indicesCarritosUsuario.size()) {
        cout << ">> Opcion invalida.\n";
        return;
    }

    int cIdx = indicesCarritosUsuario[opcPago - 1];
    CarritoDeCompras carritoPagado = carritos[cIdx];

    if (carritoPagado.productos.empty()) {
        cout << ">> El carrito esta vacio. Agrega productos antes de pagar.\n";
        return;
    }

    // --- Crear OrdenDeCompra aplicando bono si existe ---
    int lastIdOrden = ordenes.empty() ? 0 : ordenes.back().idOrden;
    OrdenDeCompra nuevaOrden;
    nuevaOrden.idOrden   = lastIdOrden + 1;
    nuevaOrden.usuario   = carritoPagado.usuario;
    nuevaOrden.productos = carritoPagado.productos;
    nuevaOrden.subtotal  = carritoPagado.subtotal;
    nuevaOrden.descuento = 0;

    if (bonoActivo) {
        nuevaOrden.descuento = nuevaOrden.subtotal * bonoActivo->porcentaje;
        cout << "\n>> Bono aplicado: -$" << nuevaOrden.descuento
             << " (" << (int)(bonoActivo->porcentaje * 100) << "%% sobre $"
             << nuevaOrden.subtotal << ")\n";
        bonoActivo->usado = true;
        reescribirBonos(bonos);
    }

    double subtotalConDescuento = nuevaOrden.subtotal - nuevaOrden.descuento;
    nuevaOrden.impuestos = subtotalConDescuento * 0.19;
    nuevaOrden.envio     = 15000.0;
    nuevaOrden.total     = subtotalConDescuento + nuevaOrden.impuestos + nuevaOrden.envio;

    ordenes.push_back(nuevaOrden);

    // --- Guardar en Ordenes.txt (formato extendido con descuento) ---
    ofstream archivoGeneral("Ordenes.txt", ios::app);
    if (archivoGeneral.is_open()) {
        archivoGeneral << nuevaOrden.idOrden << ";"
                       << nuevaOrden.usuario.idUsuario << ";"
                       << nuevaOrden.subtotal << ";"
                       << nuevaOrden.descuento << ";"
                       << nuevaOrden.impuestos << ";"
                       << nuevaOrden.envio << ";"
                       << nuevaOrden.total << ";";
        for (int i = 0; i < (int)nuevaOrden.productos.size(); i++) {
            archivoGeneral << nuevaOrden.productos[i].idProducto;
            if (i < (int)nuevaOrden.productos.size() - 1) archivoGeneral << ",";
        }
        archivoGeneral << endl;
        archivoGeneral.close();
    }

    // --- Generar archivo de orden individual ---
    string nombreArchivo = "OrdenDeCompra_" + to_string(nuevaOrden.idOrden) + ".txt";
    ofstream archivoSalida(nombreArchivo);
    if (archivoSalida.is_open()) {
        archivoSalida << "=========================================\n";
        archivoSalida << "         ORDEN DE COMPRA #" << nuevaOrden.idOrden << "\n";
        archivoSalida << "=========================================\n";
        archivoSalida << "Usuario: " << nuevaOrden.usuario.nombre << "\n";
        archivoSalida << "Correo: " << nuevaOrden.usuario.correoElectronico << "\n";
        archivoSalida << "Direccion Envio: " << nuevaOrden.usuario.direccion << "\n";
        archivoSalida << "Metodo de Pago: " << nuevaOrden.usuario.metodoDePago << "\n";
        archivoSalida << "-----------------------------------------\n";
        archivoSalida << "PRODUCTOS ADQUIRIDOS:\n";
        for (const auto& p : nuevaOrden.productos)
            archivoSalida << "- " << p.nombre << " ($" << p.precio << ")\n";
        archivoSalida << "-----------------------------------------\n";
        archivoSalida << "Subtotal  : $" << nuevaOrden.subtotal << "\n";
        if (nuevaOrden.descuento > 0)
            archivoSalida << "Descuento (BONO 50%%): -$" << nuevaOrden.descuento << "\n";
        archivoSalida << "Impuestos : $" << nuevaOrden.impuestos << "\n";
        archivoSalida << "Envio     : $" << nuevaOrden.envio << "\n";
        archivoSalida << "TOTAL     : $" << nuevaOrden.total << "\n";
        archivoSalida << "=========================================\n";
        archivoSalida.close();
        cout << "\n>> PAGO EXITOSO. Archivo '" << nombreArchivo << "' generado.\n";
    } else {
        cout << "\n>> ERROR: No se pudo generar el archivo .txt de la orden.\n";
    }

    // --- Verificar si esta orden genera un bono para la proxima compra ---
    if (nuevaOrden.total > UMBRAL_BONO) {
        vector<Bono> bonosTemp;
        cargarBonos(bonosTemp);
        int nuevoIdBono = bonosTemp.empty() ? 1 : bonosTemp.back().idBono + 1;
        Bono nuevoBono;
        nuevoBono.idBono        = nuevoIdBono;
        nuevoBono.idUsuario     = usuarioLogueado.idUsuario;
        nuevoBono.porcentaje    = PORCENTAJE_BONO;
        nuevoBono.usado         = false;
        nuevoBono.idOrdenOrigen = nuevaOrden.idOrden;
        guardarBono(nuevoBono);
        bonos.push_back(nuevoBono);
        cout << "\n>> *** FELICITACIONES! Tu orden supero $" << UMBRAL_BONO
             << ". Se ha generado un BONO DEL 50%% para tu proxima compra! ***\n";
    }

    // Eliminar el carrito pagado
    carritos.erase(carritos.begin() + cIdx);
}
 
// ============================================================
// MAIN
// ============================================================
int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
 
    vector<Usuario> usuarios;
    vector<Producto> productos;
    vector<Comentario> comentarios;
    vector<CarritoDeCompras> carritos;
    vector<OrdenDeCompra> ordenes;
    vector<Bono> bonos;
 
    cargarUsuarios(usuarios);
    cargarProductos(productos);
    cargarComentarios(comentarios, productos, usuarios);
    cargarOrdenes(ordenes, usuarios, productos);
    cargarBonos(bonos);
 
    if (usuarios.empty()) {
        cout << "\nEl vector de usuarios esta vacio. Arregla las rutas de los archivos .txt.\n";
        return 1;
    }
 
    // --- LOGIN ---
    string correo, clave;
    int userIdx = -1;
    cout << "\n--- LOGIN ---\n";
    cout << "CORREO: "; cin >> correo;
    cout << "CLAVE: ";  cin >> clave;
 
    for (int i = 0; i < (int)usuarios.size(); i++) {
        if (usuarios[i].correoElectronico == correo && usuarios[i].contrasena == clave) {
            userIdx = i;
            break;
        }
    }
    if (userIdx == -1) {
        cout << "Usuario invalido.\n";
        return 0;
    }
 
    // --- MENU PRINCIPAL ---
    int op;
    do {
        cout << "\n--- MENU DE " << aMayusculas(usuarios[userIdx].nombre) << " ---\n";
        cout << "1. Listar Productos (Stock < 15)\n";
        cout << "2. Ver Comentarios (Desde una fecha)\n";
        cout << "3. Listar Usuarios (Admin)\n";
        cout << "---- CARRITO ----\n";
        cout << "4. Crear nuevo carrito\n";
        cout << "5. Agregar producto a un carrito\n";
        cout << "6. Ver mis carritos\n";
        cout << "7. Pagar Carrito (Generar Orden de Compra)\n";
        cout << "---- ADMIN ----\n";
        cout << "8. Menu Administrativo\n";
        cout << "0. Salir\n";
        cout << "Opcion: "; cin >> op;
 
        if (op == 1) {
            cout << "\n[ PRODUCTOS CON BAJO STOCK ]\n";
            for (const auto& p : productos)
                if (p.stock < 15)
                    cout << "ID: " << p.idProducto << " | " << p.nombre << " | Stock: " << p.stock << "\n";
        }
        else if (op == 2) {
            string fechaBusqueda;
            cout << "Ingrese fecha (YYYY-MM-DD): "; cin >> fechaBusqueda;
            cout << "\n[ COMENTARIOS ]\n";
            for (const auto& c : comentarios)
                if (c.fecha >= fechaBusqueda)
                    cout << "[" << c.fecha << "] " << c.usuario.nombre
                         << " sobre " << c.producto.nombre << ": " << c.texto << "\n";
        }
        else if (op == 3) {
            cout << "\n[ USUARIOS REGISTRADOS ]\n";
            for (const auto& u : usuarios)
                cout << "Nombre: " << aMayusculas(u.nombre)
                     << " | Correo: " << u.correoElectronico << "\n";
        }
        // ---- PUNTO 1 ----
        else if (op == 4) {
            // Crear nuevo carrito (con validaci�n de m�ximo 2)
            crearCarrito(carritos, usuarios[userIdx]);
        }
        else if (op == 5) {
            // Agregar producto eligiendo a qu� carrito
            agregarProductoAlCarrito(carritos, productos, usuarios[userIdx]);
        }
        else if (op == 6) {
            // Listar carritos del usuario logueado
            listarCarritosDeUsuario(carritos, usuarios[userIdx].idUsuario);
        }
        else if (op == 7) {
            pagarCarrito(carritos, ordenes, bonos, usuarios[userIdx]);
        }
        else if (op == 8) {
            menuAdministrativo(ordenes);
        }
 
    } while (op != 0);
 
    return 0;
}