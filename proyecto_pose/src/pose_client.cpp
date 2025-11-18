/*#include <geometry_msgs/PoseStamped.h>
#include <tf/transform_datatypes.h>
#include <geometry_msgs/Quaternion.h>
#include <cmath> // para M_PI
#include <std_msgs/Float64MultiArray.h>

#include <ros/ros.h>
#include <actionlib/client/simple_action_client.h>

#include <kinova_msgs/ArmPoseAction.h>
#include <kinova_msgs/HomeArm.h>

geometry_msgs::PoseStamped current_pose;
bool pose_received = false;

// Cliente de acción global
actionlib::SimpleActionClient<kinova_msgs::ArmPoseAction>* poseClientPtr;

// Al inicio, se envía al robot a Home
// Nombre del servicio: /j2n6s300_driver/in/home_arm
// Clase kinova_msgs::HomeArm : Generada por ROS a partir de la definición de la interfaz del servicio (HomeArm.srv)
bool ServicioHome(ros::NodeHandle& nh){ 
    ros::ServiceClient homeClient = nh.serviceClient<kinova_msgs::HomeArm>("/j2n6s300_driver/in/home_arm");
    kinova_msgs::HomeArm srv; 

    if (homeClient.call(srv)) {
        // Llamada al servicio exitosa, a nivel de comunicación
        ROS_INFO("Brazo enviado a posicion home.");
        return true;
    } else {
        ROS_ERROR("No se pudo llamar al servicio home_arm.");
        return false;
    }
}

void poseCallback(const geometry_msgs::PoseStamped::ConstPtr& msg) {
    current_pose = *msg;       // guarda la pose recibida
    pose_received = true;      // marca que ya tienes datos
}

void comandosCallback(const std_msgs::Float64MultiArray::ConstPtr& msg)
{
    int opcion = (int)msg->data[0];
    double var1 = msg->data[1];
    double var2 = msg->data[2];
    double var3 = msg->data[3];

    kinova_msgs::ArmPoseGoal goal;

    if (pose_received)
    {
        if (opcion == 1)
        {
            goal.pose.header.stamp = ros::Time::now();
            goal.pose.header.frame_id = "j2n6s300_link_base";
            goal.pose.pose.position.x = current_pose.pose.position.x + var1; //var1 = xVar
            goal.pose.pose.position.y = current_pose.pose.position.y + var2; //var2 = yVar
            goal.pose.pose.position.z = current_pose.pose.position.z + var3; //var3 = zVar
            goal.pose.pose.orientation = current_pose.pose.orientation;
        }
        else
        {
            // Convertir a tf::Quaternion
            tf::Quaternion q(current_pose.pose.orientation.x, 
                             current_pose.pose.orientation.y, 
                             current_pose.pose.orientation.z, 
                             current_pose.pose.orientation.w);

            // Extraer RPY
            double roll, pitch, yaw;
            tf::Matrix3x3(q).getRPY(roll, pitch, yaw);

            // Nuevo RPY en rad
            roll  += (var1)*(M_PI/180);   //var1 = rollVar_deg
            pitch += (var2)*(M_PI/180);   //var2 = pitchVar_deg
            yaw   += (var3)*(M_PI/180);   //var3 = yawVar_deg

            // Crear cuaternión, contiene los 4 campos
            geometry_msgs::Quaternion qu = tf::createQuaternionMsgFromRollPitchYaw(roll, pitch, yaw);

            goal.pose.header.stamp = ros::Time::now();
            goal.pose.header.frame_id = "j2n6s300_link_base";
            goal.pose.pose.position = current_pose.pose.position;
            goal.pose.pose.orientation = qu;
        }
        poseClientPtr->sendGoal(goal);
        poseClientPtr->waitForResult();

        if (poseClientPtr->getState() == actionlib::SimpleClientGoalState::SUCCEEDED){
            ROS_INFO("Pose alcanzada!");}
        else{
            ROS_WARN("Movimiento fallido");}
    }
}

int main(int argc, char** argv){
    ros::init(argc, argv, "pose_client");
    ros::NodeHandle nh;

    // Cliente de acción inicializado una sola vez
    actionlib::SimpleActionClient<kinova_msgs::ArmPoseAction> poseClient("/j2n6s300_driver/pose_action/tool_pose", true);
    poseClient.waitForServer();
    poseClientPtr = &poseClient;
    
    // Evaluar si la solicitud del servicio 'home' fue exitosa
    if (!ServicioHome(nh)) {
        ROS_WARN("Continuando sin haber alcanzado home...");
    }

    // Suscripcion a ese tópico para recibir la pose del efector final
    ros::Subscriber pose_sub = nh.subscribe("/j2n6s300_driver/out/tool_pose", 1, poseCallback);
    ros::Subscriber comandos_sub = nh.subscribe("/comandos", 10, comandosCallback);

    ros::spin();
    return 0;
}*/

//Bibliotecas necesarias (*.cpp -> C++)
#include <ros/ros.h> //iniciar nodos, crear pub/sub, manejar loops (ros::spin), create services, timers, parameters, etc (base del sistema ROS)
//Manejo de acciones ROS (solo cuando se queire confirmacion+intermediate_state)
#include <actionlib/client/simple_action_client.h>
//geometry_msgs -> STANDART msg for pos,ori,vel
//(sub-division especializada de kinova_msgs) 
//(Pose, PoseStamped, Twist, Point, Quaternion)
#include <geometry_msgs/Quaternion.h>
#include <geometry_msgs/PoseStamped.h>

#include <tf/transform_datatypes.h> //tf para manejar quaterniones (necesidad de kinova)
#include <cmath> // para M_PI
//#include <std_srvs/Empty.h> //no sirve
//kinova_msgs -> SPECIAL msg ONLY for driver Kinova 
//(mensajes exactos que recibe el driver kinova)
//(ArmPoseAction, ArmJointAnglesAction, FingerPosition, PoseVelocity)
#include <kinova_msgs/HomeArm.h> 		//posicion HOME
#include <kinova_msgs/ArmPoseAction.h>	//
#include <kinova_msgs/PoseVelocity.h>   // NUEVO: para comandos de velocidad


//operador :: -> A::B means 'dentro de A, busca y dame B'
geometry_msgs::PoseStamped current_pose;//formato: namespace/msg_type
bool pose_received = false;

// Lleva al robot a su posicion home
bool ServicioHome(ros::NodeHandle& nh){
    ros::ServiceClient homeClient = nh.serviceClient<kinova_msgs::HomeArm>("/j2n6s300_driver/in/home_arm");
    kinova_msgs::HomeArm srv;

    if (homeClient.call(srv)) {
        ROS_INFO("Brazo enviado a posicion home.");
        return true;
    } else {
        ROS_ERROR("No se pudo llamar al servicio home_arm.");
        return false;
    }
}

// sub al actual_pose del efector
void poseCallback(const geometry_msgs::PoseStamped::ConstPtr& msg) {
    current_pose = *msg;       // guarda la pose recibida
    pose_received = true;      // marca que ya tienes datos
}

int main(int argc, char** argv){
    ros::init(argc, argv, "pose_client");//creacion del nodo "pose_client"
    ros::NodeHandle nh;//clase ROS que gestiona services, pub, sub, etc
	
	
	//actionClient para MANDAR poses (usa el 'action' especifico del driver para coord. especificas)
    actionlib::SimpleActionClient<kinova_msgs::ArmPoseAction> poseClient("/j2n6s300_driver/pose_action/tool_pose", true);
    poseClient.waitForServer();//espera al servidor

    // Evaluar si la solicitud del servicio 'home' fue exitosa
    if (!ServicioHome(nh)) {
        ROS_WARN("Continuando sin haber alcanzado home...");
    }
	
    double xVar, yVar, zVar;
    double rollVar_deg, pitchVar_deg, yawVar_deg;
    int opcion;
    // Suscripcion a ese tópico para recibir la pose del efector final
    ros::Subscriber sub = nh.subscribe("/j2n6s300_driver/out/tool_pose", 1, poseCallback);
    kinova_msgs::ArmPoseGoal goal;//variable que representa 
	
	// Publicador de velocidad cartesiana hacia el driver Kinova
    // Tópico visto en el rostopic list: /j2n6s300_driver/in/cartesian_velocity
    ros::Publisher vel_pub = nh.advertise<kinova_msgs::PoseVelocity>("/j2n6s300_driver/in/cartesian_velocity", 1);

    while(ros::ok())
    {
        ros::spinOnce(); //procesar callbacks

        if (pose_received)//solo cuando se reciba feedback del arm
        {
            //std::cout << "Control de 'posicion'(1) u 'orientacion'(2): " << std::endl;
            std::cout << "\nSeleccione el tipo de control:\n";
			std::cout << "  1) Incrementar posicion (dx, dy, dz)\n";
			std::cout << "  2) Incrementar orientacion (dRoll, dPitch, dYaw)\n";
			std::cout << "  3) Velocidad lineal (vx, vy, vz) + tiempo\n";
			std::cout << "  4) Velocidad angular (wx, wy, wz) + tiempo\n";
			std::cout << "  0) Salir\n";
			std::cout << "Opcion: ";
			std::cin >> opcion;
            if (opcion == 0) //se desea salir del programa
			{
				 std::cout << "Saliendo del programa...\n";
				break;
			}
            else if (opcion == 1)//desp.rel. XYZ [m]
            {
                std::cout << "Ingrese los incrementos de posición en x y z:" << std::endl;
                std::cin >> xVar >> yVar >> zVar;//te desplazas respecto a lo actual (dx dy dz)[m]

                goal.pose.header.stamp = ros::Time::now();
                goal.pose.header.frame_id = "j2n6s300_link_base";
                goal.pose.pose.position.x = current_pose.pose.position.x + xVar;
                goal.pose.pose.position.y = current_pose.pose.position.y + yVar;
                goal.pose.pose.position.z = current_pose.pose.position.z + zVar;
                goal.pose.pose.orientation = current_pose.pose.orientation; 

                //envias lo deseado (construye un armPoseGoal)
                poseClient.sendGoal(goal);
                poseClient.waitForResult();

                if(poseClient.getState() == actionlib::SimpleClientGoalState::SUCCEEDED)
                {
                    ROS_INFO("Pose alcanzada!");
                }
                else
                {
                    ROS_WARN("Movimiento fallido");
                } 

            }   
			else if (opcion == 2)//rot.rel. RPY (sale raro/mal)[º]
            {
                std::cout << "Ingrese los incrementos de orientacion en roll pitch yaw:" << std::endl;
                std::cin >> rollVar_deg >> pitchVar_deg >> yawVar_deg;//(dR dP dY)[]
                
                // Convertir a tf::Quaternion
                tf::Quaternion q(current_pose.pose.orientation.x, current_pose.pose.orientation.y, current_pose.pose.orientation.z, current_pose.pose.orientation.w);

                // Extraer RPY
                double roll, pitch, yaw;
                tf::Matrix3x3(q).getRPY(roll, pitch, yaw);

                // Nuevo RPY en rad, te mueves respecto a lo actual
                roll += (rollVar_deg)*(M_PI/180);
                pitch += (pitchVar_deg)*(M_PI/180);
                yaw += (yawVar_deg)*(M_PI/180);

                // Crear cuaternión, contiene los 4 campos
                geometry_msgs::Quaternion qu = tf::createQuaternionMsgFromRollPitchYaw(roll, pitch, yaw);

                goal.pose.header.stamp = ros::Time::now();
                goal.pose.header.frame_id = "j2n6s300_link_base";
                goal.pose.pose.position = current_pose.pose.position;
                goal.pose.pose.orientation = qu;

                //envias lo deseado (construye un armPoseGoal)
                poseClient.sendGoal(goal);
                poseClient.waitForResult();

                if(poseClient.getState() == actionlib::SimpleClientGoalState::SUCCEEDED)
                {
                    ROS_INFO("Pose alcanzada!");
                }
                else
                {
                    ROS_WARN("Movimiento fallido");
                } 

            }
			else if (opcion == 3)//vel.lin.[m/s]+time[s] 
			{
				// ----------------------------------------------
				// OPCION 3: CONTROL POR VELOCIDAD LINEAL
				// ----------------------------------------------
				double vx, vy, vz, tiempo;
				std::cout << "\n[Control por velocidad lineal]\n";
				std::cout << "Ingrese vx vy vz t (m/s,s): ";
				std::cin >> vx >> vy >> vz >> tiempo;
				
				// Pequeña saturacion de seguridad (pueden ajustar estos limites)
				const double MAX_VEL_LIN = 0.2;  // 0.2 m/s
				if (std::abs(vx) > MAX_VEL_LIN) vx = (vx > 0 ? MAX_VEL_LIN : -MAX_VEL_LIN);
				if (std::abs(vy) > MAX_VEL_LIN) vy = (vy > 0 ? MAX_VEL_LIN : -MAX_VEL_LIN);
				if (std::abs(vz) > MAX_VEL_LIN) vz = (vz > 0 ? MAX_VEL_LIN : -MAX_VEL_LIN);

				kinova_msgs::PoseVelocity vel_msg;
				vel_msg.twist_linear_x  = vx;
				vel_msg.twist_linear_y  = vy;
				vel_msg.twist_linear_z  = vz;
				vel_msg.twist_angular_x = 0.0;
				vel_msg.twist_angular_y = 0.0;
				vel_msg.twist_angular_z = 0.0;

				// Publicar a una frecuencia fija mientras dure "tiempo"
				// Ejemplo: 100 Hz = 0.01 s entre mensajes
				double freq = 100.0;
				ros::Rate r(freq);
				int steps = static_cast<int>(tiempo * freq);

				ROS_INFO("Aplicando velocidad lineal (%.3f, %.3f, %.3f) m/s durante %.2f s",
						 vx, vy, vz, tiempo);

				for (int i = 0; i < steps && ros::ok(); ++i)
				{
					vel_pub.publish(vel_msg);
					ros::spinOnce();    // por si llega nueva pose, etc.
					r.sleep();
				}

				// Al final, mandar velocidad cero por seguridad
				vel_msg.twist_linear_x = 0.0;
				vel_msg.twist_linear_y = 0.0;
				vel_msg.twist_linear_z = 0.0;
				vel_pub.publish(vel_msg);

				ROS_INFO("Movimiento por velocidad lineal terminado.");
			}
			else if (opcion == 4)//vel.ang.[º/s]+time[s]
			{
				// ----------------------------------------------
				// OPCION 4: CONTROL POR VELOCIDAD ANGULAR
				// ----------------------------------------------
				double wx, wy, wz, tiempo;
				std::cout << "\n[Control por velocidad angular]\n";
				std::cout << "Ingrese wx wy wz t(º/s,s): ";
				std::cin >> wx >> wy >> wz >> tiempo;
				
				const double MAX_VEL_ANG = 0.5;  // 0.5 rad/s (ajustar segun pruebas)
				if (std::abs(wx) > MAX_VEL_ANG) wx = (wx > 0 ? MAX_VEL_ANG : -MAX_VEL_ANG);
				if (std::abs(wy) > MAX_VEL_ANG) wy = (wy > 0 ? MAX_VEL_ANG : -MAX_VEL_ANG);
				if (std::abs(wz) > MAX_VEL_ANG) wz = (wz > 0 ? MAX_VEL_ANG : -MAX_VEL_ANG);

				kinova_msgs::PoseVelocity vel_msg;
				vel_msg.twist_linear_x  = 0.0;
				vel_msg.twist_linear_y  = 0.0;
				vel_msg.twist_linear_z  = 0.0;
				vel_msg.twist_angular_x = wx;
				vel_msg.twist_angular_y = wy;
				vel_msg.twist_angular_z = wz;

				double freq = 100.0;
				ros::Rate r(freq);
				int steps = static_cast<int>(tiempo * freq);

				ROS_INFO("Aplicando velocidad angular (%.3f, %.3f, %.3f) rad/s durante %.2f s",
						 wx, wy, wz, tiempo);

				for (int i = 0; i < steps && ros::ok(); ++i)
				{
					vel_pub.publish(vel_msg);
					ros::spinOnce();
					r.sleep();
				}

				// Detener rotacion
				vel_msg.twist_angular_x = 0.0;
				vel_msg.twist_angular_y = 0.0;
				vel_msg.twist_angular_z = 0.0;
				vel_pub.publish(vel_msg);

				ROS_INFO("Movimiento por velocidad angular terminado.");
			}
			else //opcion invalida, no hace nada
			{
				std::cout << "Opcion invalida.\n";
			}
			
        }
		else //el arm no responde, volver a esperar
		{
			ROS_WARN("Aun no se recibe la pose actual del efector final.");
            ros::Duration(0.5).sleep();
            continue;
		}
	}
    return 0;
}