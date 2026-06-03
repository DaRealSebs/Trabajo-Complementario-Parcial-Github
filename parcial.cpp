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

        if (linea.empty())
            continue;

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
        }
        catch (...) {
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

        if (linea.empty())
            continue;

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
        }
        catch (...) {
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

        if (linea.empty())
            continue;

        stringstream ss(linea);

        Comentario c;

        string temp;
        string nombreProd;
        string nombreUsr;

        try {

            getline(ss, temp, ',');
            if (temp.empty()) continue;

            c.idComentario = stoi(temp);

            getline(ss, nombreProd, ',');
            getline(ss, nombreUsr, ',');
            getline(ss, c.texto, ',');
            getline(ss, c.fecha);

            limpiarSalto(c.fecha);

            for (const auto& p : prods) {
                if (p.nombre == nombreProd) {
                    c.producto = p;
                    break;
                }
            }

            for (const auto& u : usrs) {
                if (u.nombre == nombreUsr) {
                    c.usuario = u;
                    break;
                }
            }

            v.push_back(c);
        }
        catch (...) {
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

    if (!archivo.is_open())
        return;

    string linea;

    while(getline(archivo, linea))
    {
        stringstream ss(linea);

        OrdenDeCompra orden;

        string temp;
        string listaProductos;

        getline(ss, temp, ';');
        orden.idOrden = stoi(temp);

        int idUsuario;

        getline(ss, temp, ';');
        idUsuario = stoi(temp);

        getline(ss, temp, ';');
        orden.subtotal = stod(temp);

        getline(ss, temp, ';');
        orden.impuestos = stod(temp);

        getline(ss, temp, ';');
        orden.envio = stod(temp);

        getline(ss, temp, ';');
        orden.total = stod(temp);

        getline(ss, listaProductos);

        for(const auto& u : usuarios)
        {
            if(u.idUsuario == idUsuario)
            {
                orden.usuario = u;
                break;
            }
        }

        stringstream ssProd(listaProductos);

        while(getline(ssProd, temp, ','))
        {
            int idProd = stoi(temp);

            for(const auto& p : productos)
            {
                if(p.idProducto == idProd)
                {
                    orden.productos.push_back(p);
                    break;
                }
            }
        }

        ordenes.push_back(orden);
    }

    archivo.close();
}

void listarProductosMasVendidos(const vector<OrdenDeCompra>& ordenes)
{
    vector<EstadisticaProducto> estadisticas;

    for (const auto& orden : ordenes)
    {
        for (const auto& producto : orden.productos)
        {
            bool encontrado = false;

            for (auto& est : estadisticas)
            {
                if (est.idProducto == producto.idProducto)
                {
                    est.cantidadVendida++;

                    if(find(est.ordenes.begin(),
                            est.ordenes.end(),
                            orden.idOrden) == est.ordenes.end())
                    {
                        est.ordenes.push_back(orden.idOrden);
                    }

                    encontrado = true;
                    break;
                }
            }

            if(!encontrado)
            {
                EstadisticaProducto nuevo;

                nuevo.idProducto = producto.idProducto;
                nuevo.nombre = producto.nombre;
                nuevo.cantidadVendida = 1;
                nuevo.ordenes.push_back(orden.idOrden);

                estadisticas.push_back(nuevo);
            }
        }
    }

    sort(estadisticas.begin(),
         estadisticas.end(),
         [](const EstadisticaProducto& a,
            const EstadisticaProducto& b)
         {
             return a.cantidadVendida > b.cantidadVendida;
         });

    cout << "\n=========== REPORTE GENERAL DE VENTAS ===========\n";

    for(const auto& est : estadisticas)
    {
        cout << "\nID Producto: "
             << est.idProducto;

        cout << "\nNombre: "
             << est.nombre;

        cout << "\nCantidad Vendida Total: "
             << est.cantidadVendida;

        cout << "\nOrdenes: ";

        for(int id : est.ordenes)
        {
            cout << id << " ";
        }

        cout << "\n------------------------------------\n";
    }
}

void mostrarGanancias(const vector<OrdenDeCompra>& ordenes)
{
    double subtotal = 0;
    double impuestos = 0;
    double total = 0;

    for(const auto& orden : ordenes)
    {
        subtotal += orden.subtotal;
        impuestos += orden.impuestos;
        total += orden.total;
    }

    cout << "\n===== GANANCIAS DE LA PLATAFORMA =====\n";
    cout << "Subtotal General: $" << subtotal << endl;
    cout << "Impuestos Generales: $" << impuestos << endl;
    cout << "Total General: $" << total << endl;
}

void menuAdministrativo(const vector<OrdenDeCompra>& ordenes)
{
    int opAdmin;

    do
    {
        cout << "\n===== MENU ADMINISTRATIVO =====\n";
        cout << "1. Productos mas vendidos\n";
        cout << "2. Ganancias de la plataforma\n";
        cout << "0. Volver\n";
        cout << "Opcion: ";
        cin >> opAdmin;

        if(opAdmin == 1)
        {
            listarProductosMasVendidos(ordenes);
        }
        else if(opAdmin == 2)
        {
            mostrarGanancias(ordenes);
        }

    } while(opAdmin != 0);
}

// PUNTO 1 - contar carritos de un usuario
int contarCarritosDeUsuario(vector<CarritoDeCompras>& carritos, int idUsuario) {
    int contador = 0;
    for (const auto& c : carritos) {
        if (c.usuario.idUsuario == idUsuario) contador++;
    }
    return contador;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    vector<Usuario> usuarios;
    vector<Producto> productos;
    vector<Comentario> comentarios;
    vector<CarritoDeCompras> carritos;
    vector<OrdenDeCompra> ordenes;
    cargarUsuarios(usuarios);
    cargarProductos(productos);
    cargarComentarios(comentarios, productos, usuarios);
    cargarOrdenes(ordenes, usuarios, productos);

    if (usuarios.empty()) {
        cout << "\nEl vector de usuarios esta vacio. Arregla las rutas de los archivos .txt antes de continuar." << endl;
        return 1;
    }

    string correo, clave;
    int userIdx = -1;
    cout << "\n--- LOGIN ---" << endl;
    cout << "CORREO: "; cin >> correo;
    cout << "CLAVE: "; cin >> clave;

    for (int i = 0; i < usuarios.size(); i++) {
        if (usuarios[i].correoElectronico == correo && usuarios[i].contrasena == clave) {
            userIdx = i;
            break;
        }
    }

    if (userIdx == -1) {
        cout << "Usuario invalido." << endl;
        return 0;
    }

    int op;
    do {
        cout << "\n--- MENU DE " << aMayusculas(usuarios[userIdx].nombre) << " ---" << endl;
        cout << "1. Listar Productos (Stock < 15)" << endl;
        cout << "2. Ver Comentarios (Desde una fecha)" << endl;
        cout << "3. Listar Usuarios (Admin)" << endl;
        cout << "4. Adicionar al Carrito" << endl;
        cout << "5. Ver mi Carrito" << endl;
        cout << "6. Pagar Carrito (Generar Orden de Compra)" << endl;
        cout << "7. Menú Administrativo" << endl;
        cout << "0. Salir" << endl;
        cout << "Opcion: "; cin >> op;

        if (op == 1) { 
            cout << "\n[ PRODUCTOS CON BAJO STOCK ]\n";
            for (const auto& p : productos) {
                if (p.stock < 15) cout << "ID: " << p.idProducto << " | " << p.nombre << " | Stock: " << p.stock << endl;
            }
        } 
        else if (op == 2) { 
            string fechaBusqueda;
            cout << "Ingrese fecha (YYYY-MM-DD): "; cin >> fechaBusqueda;
            cout << "\n[ COMENTARIOS ]\n";
            for (const auto& c : comentarios) {
                if (c.fecha >= fechaBusqueda) {
                    cout << "[" << c.fecha << "] " << c.usuario.nombre << " sobre " << c.producto.nombre << ": " << c.texto << endl;
                }
            }
        }
        else if (op == 3) { 
            cout << "\n[ USUARIOS REGISTRADOS ]\n";
            for (const auto& u : usuarios) {
                cout << "Nombre: " << aMayusculas(u.nombre) << " | Correo: " << u.correoElectronico << endl;
            }
        }
        else if (op == 4) { 
            // PUNTO 1 - validacion maximo 2 carritos
            if (contarCarritosDeUsuario(carritos, usuarios[userIdx].idUsuario) >= 2) {
                cout << "No puede tener mas de 2 carritos." << endl;
            } else {
                int idB;
                cout << "ID del Producto a comprar: "; cin >> idB;
                bool encontrado = false;
                for (auto& p : productos) {
                    if (p.idProducto == idB && p.stock > 0) {
                        int cIdx = -1;
                        for (int j = 0; j < carritos.size(); j++) {
                            if (carritos[j].usuario.idUsuario == usuarios[userIdx].idUsuario) cIdx = j;
                        }

                        if (cIdx == -1) {
                            int lastId = (carritos.empty()) ? 0 : carritos.back().idCarrito;
                            CarritoDeCompras nuevo;
                            nuevo.idCarrito = lastId + 1;
                            nuevo.usuario = usuarios[userIdx];
                            carritos.push_back(nuevo);
                            cIdx = carritos.size() - 1;
                        }
                        carritos[cIdx].productos.push_back(p);
                        carritos[cIdx].subtotal += p.precio;
                        p.stock--;
                        cout << ">> Agregado al carrito con exito! Stock restante de " << p.nombre << ": " << p.stock << endl;
                        encontrado = true;
                        break;
                    }
                }
                if (!encontrado) cout << "Producto no encontrado o sin stock." << endl;
            }
        }
        else if (op == 5) { 
            // PUNTO 1 - listar solo los carritos del usuario logueado
            cout << "\n[ MI CARRITO ]\n";
            bool tieneCarrito = false;
            for (const auto& c : carritos) {
                if (c.usuario.idUsuario == usuarios[userIdx].idUsuario) {
                    tieneCarrito = true;
                    cout << "Carrito #" << c.idCarrito << endl;
                    for (const auto& pr : c.productos) cout << "- " << pr.nombre << " ($" << pr.precio << ")" << endl;
                    cout << "Subtotal: $" << c.subtotal << endl;
                }
            }
            if (!tieneCarrito) cout << "No tiene carritos creados aun." << endl;
        }else if (op == 6) {
            // PUNTO 2 - Generar orden de compra y archivo .txt
            vector<int> indicesCarritosUsuario;
            for (int j = 0; j < carritos.size(); j++) {
                if (carritos[j].usuario.idUsuario == usuarios[userIdx].idUsuario) {
                    indicesCarritosUsuario.push_back(j);
                }
            }

            if (indicesCarritosUsuario.empty()) {
                cout << ">> No tienes carritos activos para pagar." << endl;
            } else {
                cout << "\n--- PAGAR CARRITO ---" << endl;
                for (int i = 0; i < indicesCarritosUsuario.size(); i++) {
                    cout << i + 1 << ". Pagar Carrito #" << carritos[indicesCarritosUsuario[i]].idCarrito 
                         << " (Subtotal: $" << carritos[indicesCarritosUsuario[i]].subtotal << ")" << endl;
                }
                
                int opcPago;
                cout << "Elige un carrito para pagar (0 para cancelar): "; cin >> opcPago;

                if (opcPago > 0 && opcPago <= indicesCarritosUsuario.size()) {
                    int cIdx = indicesCarritosUsuario[opcPago - 1]; // Índice real en el vector carritos
                    CarritoDeCompras carritoPagado = carritos[cIdx];

                    // 1. Crear el objeto OrdenDeCompra
                    int lastIdOrden = (ordenes.empty()) ? 0 : ordenes.back().idOrden;
                    OrdenDeCompra nuevaOrden;
                    nuevaOrden.idOrden = lastIdOrden + 1;
                    nuevaOrden.usuario = carritoPagado.usuario;
                    nuevaOrden.productos = carritoPagado.productos;
                    nuevaOrden.subtotal = carritoPagado.subtotal;
                    nuevaOrden.impuestos = carritoPagado.subtotal * 0.19; // Suponemos 19% de IVA
                    nuevaOrden.envio = 15000.0; // Costo de envío fijo de ejemplo
                    nuevaOrden.total = nuevaOrden.subtotal + nuevaOrden.impuestos + nuevaOrden.envio;

                    ordenes.push_back(nuevaOrden);

                    ofstream archivoGeneral("Ordenes.txt", ios::app);
                    if (archivoGeneral.is_open())
                    {
                        archivoGeneral
                        << nuevaOrden.idOrden << ";"
                        << nuevaOrden.usuario.idUsuario << ";"
                        << nuevaOrden.subtotal << ";"
                        << nuevaOrden.impuestos << ";"
                        << nuevaOrden.envio << ";"
                        << nuevaOrden.total << ";";

                    for (int i = 0; i < nuevaOrden.productos.size(); i++)
                    {
                        archivoGeneral << nuevaOrden.productos[i].idProducto;

                        if (i < nuevaOrden.productos.size() - 1)
                            archivoGeneral << ",";
                    }

                    archivoGeneral << endl;

                    archivoGeneral.close();
                }

                    // 2. Generar el archivo .txt
                    string nombreArchivo = "OrdenDeCompra_" + to_string(nuevaOrden.idOrden) + ".txt";
                    ofstream archivoSalida(nombreArchivo);

                    if (archivoSalida.is_open()) {
                        archivoSalida << "=========================================\n";
                        archivoSalida << "            ORDEN DE COMPRA #" << nuevaOrden.idOrden << "\n";
                        archivoSalida << "=========================================\n";
                        archivoSalida << "Usuario: " << nuevaOrden.usuario.nombre << "\n";
                        archivoSalida << "Correo: " << nuevaOrden.usuario.correoElectronico << "\n";
                        archivoSalida << "Direccion Envio: " << nuevaOrden.usuario.direccion << "\n";
                        archivoSalida << "Metodo de Pago: " << nuevaOrden.usuario.metodoDePago << "\n";
                        archivoSalida << "-----------------------------------------\n";
                        archivoSalida << "PRODUCTOS ADQUIRIDOS:\n";
                        for (const auto& p : nuevaOrden.productos) {
                            archivoSalida << "- " << p.nombre << " ($" << p.precio << ")\n";
                        }
                        archivoSalida << "-----------------------------------------\n";
                        archivoSalida << "Subtotal  : $" << nuevaOrden.subtotal << "\n";
                        archivoSalida << "Impuestos : $" << nuevaOrden.impuestos << "\n";
                        archivoSalida << "Envio     : $" << nuevaOrden.envio << "\n";
                        archivoSalida << "TOTAL     : $" << nuevaOrden.total << "\n";
                        archivoSalida << "=========================================\n";
                        
                        archivoSalida.close();
                        cout << "\n>> PAGO EXITOSO. Se ha generado el archivo '" << nombreArchivo << "' correctamente." << endl;
                    } else {
                        cout << "\n>> ERROR: No se pudo generar el archivo .txt de la orden." << endl;
                    }

                    // 3. Eliminar el carrito de compras (ya que fue pagado)
                    carritos.erase(carritos.begin() + cIdx);
                } else if (opcPago != 0) {
                    cout << "Opcion invalida." << endl;
                }
            }
        }
        else if (op == 7) {
			menuAdministrativo(ordenes);
		}
			
    } while (op != 0);

    return 0;
}
