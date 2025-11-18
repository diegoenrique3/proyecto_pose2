#include <ros/ros.h>
#include <std_msgs/Float64MultiArray.h>
#include <iostream>

int main(int argc, char** argv){
    ros::init(argc, argv, "comandos_node");
    ros::NodeHandle nh;
    ros::Publisher pub = nh.advertise<std_msgs::Float64MultiArray>("/comandos", 10);

    int opcion;
    double var1, var2, var3;

    while(ros::ok())
    {
        std::cout << "Control de 'posicion'(1) u 'orientacion'(2): " << std::endl;
        std::cin >> opcion;

        if (opcion == 1)
        {
            std::cout << "Ingrese los incrementos de posición en x y z:" << std::endl;
        }
        else
        {
            std::cout << "Ingrese los incrementos de orientacion en roll pitch yaw:" << std::endl;
        }

        std::cin >> var1 >> var2 >> var3;

        //Creando mensaje
        std_msgs::Float64MultiArray msg;
        msg.data.resize(4);
        msg.data[0] = opcion;  // opción como número entero
        msg.data[1] = var1;
        msg.data[2] = var2;
        msg.data[3] = var3;

        //Publicando
        pub.publish(msg);
        ros::spinOnce();
    }
    return 0;
}